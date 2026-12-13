#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// One course record stores the course number, title, and prerequisite numbers.
struct Course {
    std::string courseNumber;
    std::string title;
    std::vector<std::string> prerequisites;
};

using CourseTable = std::unordered_map<std::string, Course>;

// Remove whitespace at the beginning and end of a field or user entry.
std::string trim(const std::string& value) {
    const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    }).base();

    if (first >= last) {
        return "";
    }
    return std::string(first, last);
}

// Normalize identifiers so a lookup works even if the user types lowercase letters.
std::string normalizeCourseNumber(const std::string& value) {
    std::string result = trim(value);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) {
        return static_cast<char>(std::toupper(ch));
    });
    return result;
}

// Parse one CSV record, including quoted titles containing commas and escaped quotes.
bool parseCsvLine(const std::string& line, std::vector<std::string>& fields,
                  std::string& errorMessage) {
    fields.clear();
    std::string field;
    bool insideQuotes = false;
    bool quoteClosed = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];

        if (insideQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    insideQuotes = false;
                    quoteClosed = true;
                }
            } else {
                field += ch;
            }
            continue;
        }

        if (quoteClosed) {
            if (ch == ',') {
                fields.push_back(trim(field));
                field.clear();
                quoteClosed = false;
            } else if (std::isspace(static_cast<unsigned char>(ch)) == 0) {
                errorMessage = "Unexpected character after a closing quote.";
                return false;
            }
            continue;
        }

        if (ch == ',') {
            fields.push_back(trim(field));
            field.clear();
        } else if (ch == '"') {
            // A quote may start a field after optional whitespace, but not appear mid-field.
            if (trim(field).empty()) {
                field.clear();
                insideQuotes = true;
            } else {
                errorMessage = "A quote appeared inside an unquoted field.";
                return false;
            }
        } else {
            field += ch;
        }
    }

    if (insideQuotes) {
        errorMessage = "A quoted field was not closed.";
        return false;
    }

    fields.push_back(trim(field));
    return true;
}

// Load into a temporary table so a bad file does not erase previously loaded courses.
bool loadCourseData(const std::string& fileName, CourseTable& courses) {
    std::ifstream input(fileName);
    if (!input.is_open()) {
        std::cerr << "Error: Could not open file '" << fileName << "'.\n";
        return false;
    }

    CourseTable newCourses;
    std::string line;
    std::size_t lineNumber = 0;
    std::size_t courseCount = 0;

    while (std::getline(input, line)) {
        ++lineNumber;

        // Ignore a UTF-8 byte-order mark if one is present at the start of the file.
        if (lineNumber == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }

        if (trim(line).empty()) {
            continue;
        }

        std::vector<std::string> fields;
        std::string parseError;
        if (!parseCsvLine(line, fields, parseError)) {
            std::cerr << "Format error on line " << lineNumber << ": " << parseError << "\n";
            return false;
        }
        if (fields.size() < 2) {
            std::cerr << "Format error on line " << lineNumber
                      << ": each course needs a course number and title.\n";
            return false;
        }

        Course course;
        course.courseNumber = normalizeCourseNumber(fields[0]);
        course.title = trim(fields[1]);
        if (course.courseNumber.empty() || course.title.empty()) {
            std::cerr << "Format error on line " << lineNumber
                      << ": course number and title cannot be blank.\n";
            return false;
        }

        // The supplied file ends some prerequisite lists with extra commas. Ignore only
        // empty fields at the end; an empty field between prerequisites is a format error.
        std::size_t lastPrerequisiteField = fields.size();
        while (lastPrerequisiteField > 2 && fields[lastPrerequisiteField - 1].empty()) {
            --lastPrerequisiteField;
        }
        for (std::size_t i = 2; i < lastPrerequisiteField; ++i) {
            const std::string prerequisite = normalizeCourseNumber(fields[i]);
            if (prerequisite.empty()) {
                std::cerr << "Format error on line " << lineNumber
                          << ": a prerequisite field is blank between other values.\n";
                return false;
            }
            course.prerequisites.push_back(prerequisite);
        }

        if (newCourses.find(course.courseNumber) != newCourses.end()) {
            std::cerr << "Format error on line " << lineNumber << ": duplicate course number "
                      << course.courseNumber << ".\n";
            return false;
        }

        newCourses.emplace(course.courseNumber, std::move(course));
        ++courseCount;
    }

    if (input.bad()) {
        std::cerr << "Error: A problem occurred while reading '" << fileName << "'.\n";
        return false;
    }
    input.close();

    if (courseCount == 0) {
        std::cerr << "Error: The file contains no course records.\n";
        return false;
    }

    // Check after loading every course so prerequisites may appear later in the file.
    for (const auto& entry : newCourses) {
        const Course& course = entry.second;
        for (const std::string& prerequisiteNumber : course.prerequisites) {
            if (newCourses.find(prerequisiteNumber) == newCourses.end()) {
                std::cerr << "Format error: course " << course.courseNumber
                          << " lists missing prerequisite " << prerequisiteNumber << ".\n";
                return false;
            }
        }
    }

    courses = std::move(newCourses);
    std::cout << "Loaded " << courseCount << " courses from '" << fileName << "'.\n";
    return true;
}

// Print every course in alphanumeric order by its course number.
void printCourseList(const CourseTable& courses) {
    std::vector<std::string> courseNumbers;
    courseNumbers.reserve(courses.size());
    for (const auto& entry : courses) {
        courseNumbers.push_back(entry.first);
    }
    std::sort(courseNumbers.begin(), courseNumbers.end());

    std::cout << "\nCourse List (alphanumeric order)\n";
    for (const std::string& number : courseNumbers) {
        const Course& course = courses.at(number);
        std::cout << course.courseNumber << ": " << course.title << "\n";
    }
}

// Find a course and show each prerequisite with its title for advisor reference.
void printCourseInformation(const CourseTable& courses, const std::string& requestedNumber) {
    const std::string key = normalizeCourseNumber(requestedNumber);
    const auto found = courses.find(key);
    if (found == courses.end()) {
        std::cout << "Course " << key << " was not found. Check the course number and try again.\n";
        return;
    }

    const Course& course = found->second;
    std::cout << "\n" << course.courseNumber << ": " << course.title << "\n";
    std::cout << "Prerequisites:\n";
    if (course.prerequisites.empty()) {
        std::cout << "  None\n";
        return;
    }

    for (const std::string& prerequisiteNumber : course.prerequisites) {
        const auto prerequisite = courses.find(prerequisiteNumber);
        if (prerequisite != courses.end()) {
            std::cout << "  " << prerequisite->second.courseNumber << ": "
                      << prerequisite->second.title << "\n";
        }
    }
}

int main() {
    CourseTable courses;
    bool dataLoaded = false;
    std::string option;

    std::cout << "ABCU Computer Science Advising Program\n";

    while (true) {
        std::cout << "\nMenu\n"
                  << "  1. Load course data\n"
                  << "  2. Print the course list\n"
                  << "  3. Find a course\n"
                  << "  9. Exit\n"
                  << "Enter an option: ";

        if (!std::getline(std::cin, option)) {
            std::cout << "\nInput ended. Exiting program.\n";
            break;
        }
        option = trim(option);

        if (option == "1") {
            std::string fileName;
            std::cout << "Enter the course data file name: ";
            if (!std::getline(std::cin, fileName)) {
                std::cout << "\nInput ended. Exiting program.\n";
                break;
            }
            fileName = trim(fileName);
            if (fileName.empty()) {
                std::cout << "File name cannot be blank.\n";
                continue;
            }
            if (loadCourseData(fileName, courses)) {
                dataLoaded = true;
            }
        } else if (option == "2") {
            if (!dataLoaded) {
                std::cout << "Please load the course data first by choosing option 1.\n";
            } else {
                printCourseList(courses);
            }
        } else if (option == "3") {
            if (!dataLoaded) {
                std::cout << "Please load the course data first by choosing option 1.\n";
                continue;
            }

            std::string courseNumber;
            std::cout << "Enter a course number: ";
            if (!std::getline(std::cin, courseNumber)) {
                std::cout << "\nInput ended. Exiting program.\n";
                break;
            }
            courseNumber = trim(courseNumber);
            if (courseNumber.empty()) {
                std::cout << "Course number cannot be blank.\n";
            } else {
                printCourseInformation(courses, courseNumber);
            }
        } else if (option == "9") {
            std::cout << "Thank you for using the advising program. Goodbye.\n";
            break;
        } else {
            std::cout << "Invalid option. Enter 1, 2, 3, or 9.\n";
        }
    }

    return 0;
}

