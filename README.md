CS 300: Data Structures and Algorithms

### Portfolio artifacts

- `CS300_ProjectOne_Runtime_Memory_Analysis.md` compares the runtime and memory use of the vector, hash table, and binary search tree, and explains why I chose a hash table for the advising program.
- `ProjectTwo.cpp` is the C++ advising program. It loads course data into a hash table, prints the course list in alphanumeric order, and looks up a course with its prerequisite titles.

### Reflection

**What problem was I solving?**

I worked on an advising program for ABC University. Computer Science advisors needed a way to load the course catalog, see all courses in alphanumeric order, and look up a course with its prerequisites so they could help students plan their schedules.

**How did I approach the problem, and why are data structures important?**

I compared a vector, a hash table, and a binary search tree before choosing how to store the courses. I used a hash table keyed by course number because the program often needs to find a course or confirm that a prerequisite exists. Data structures matter because they affect how quickly a program can find, add, and organize information. I still sort the hash table's course numbers when the advisor asks to see the full list.

**How did I overcome roadblocks?**

The input file had a few details that needed careful handling. Some rows ended with blank fields when a course had no prerequisites, a quoted course title could contain a comma, and a prerequisite could refer to a course listed later in the file. I handled the blank trailing fields, parsed commas only when they were outside quotes, and checked prerequisites after loading all the courses. I also tested missing files, bad rows, duplicate course numbers, missing prerequisites, and invalid menu choices.

**How did this work expand my approach to designing software and developing programs?**

I learned to plan the program before coding by writing pseudocode and comparing the data structures. That helped me break the program into smaller jobs, such as reading the file, validating courses, printing the sorted list, and finding one course. It also helped me think about both the program's normal steps and the errors a user might run into.

**How has my work changed the way I write maintainable, readable, and adaptable programs?**

I used names that describe what each function does and kept file parsing, loading, searching, and printing in separate functions. I used a `Course` structure to keep each course's information together and added comments for the less obvious parts, like parsing quoted CSV fields. Separating these responsibilities makes the code easier for me to follow and gives me a clearer place to make changes if the file format or advising features grow later.

