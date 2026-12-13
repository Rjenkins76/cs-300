# CS 300 Project One: Runtime and Memory Analysis

I compared a vector, hash table, and binary search tree for storing the ABCU Computer Science course catalog. The program reads one course per nonblank input record. A course number is the key, and each course also stores its title and prerequisite numbers.

## Variables used

- `n` is the number of courses.
- `p` is the number of prerequisite references in the file.
- `B` is the total number of input characters read and parsed.
- `h` is the height of the binary search tree.

The table assumes course numbers are short, fixed-format identifiers. CSV reading and parsing takes `O(B)` across the file. File-open and close checks each happen once. Required-field checks happen once per course record. Prerequisite lookups happen once for each listed prerequisite.

| Data structure | Course duplicate check and insert | Prerequisite validation | Total load time | Memory |
| --- | --- | --- | --- | --- |
| Vector | Finding duplicates can scan all `n` courses for each course: `O(n^2)` total. Appending is amortized `O(1)` per course. | Each of the `p` prerequisites can require scanning all `n` courses: `O(pn)`. | `O(B + n^2 + pn)` | `O(n)` for the course records. |
| Hash table | Expected insert and duplicate-check time is `O(1)` per course, or `O(n)` total. With many collisions, it can be `O(n)` per course, or `O(n^2)` total. | Expected `O(1)` lookup per prerequisite, or `O(p)` total. In the collision worst case, `O(n)` per lookup, or `O(pn)` total. | Expected `O(B + n + p)`; worst case `O(B + n^2 + pn)`. | `O(n)` for the courses, buckets, and entries. |
| Binary search tree | Each insertion takes `O(h)`, so loading courses takes `O(nh)`. | Each prerequisite lookup takes `O(h)`, so validation takes `O(ph)`. | `O(B + (n + p)h)`. If balanced, `h = O(log n)`; if unbalanced, `h = O(n)` and the worst case is `O(B + n^2 + pn)`. | `O(n)` for tree nodes, plus `O(h)` stack space for recursive in-order printing. |

## Tradeoffs and recommendation

The vector is straightforward and uses memory proportional to the number of courses, but searching it for duplicates and prerequisites takes longer as the catalog grows. The binary search tree can print courses in sorted order with an in-order traversal, but its speed depends on staying balanced. An ordinary tree can become a chain.

I recommend the hash table for the advising program because the main tasks are finding a course and checking its prerequisites by course number. Those lookups are expected to take constant time. When an advisor asks for the full catalog, the program can copy the keys into a vector, sort them, and print the courses in alphanumeric order. The hash table does not keep a sorted order by itself, and collisions can make its worst-case runtime slower.
