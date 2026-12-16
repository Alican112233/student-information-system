# User Manual

Start the system with `./scripts/start.sh` first (see [INSTALL.md](INSTALL.md)). Then run commands from the project folder:

```
./sis <command> [options]
```

| Command | Purpose |
|---|---|
| `add` | Add a student |
| `list` | List all students, ordered by ID |
| `update` | Change one or more fields of a student |
| `delete` | Delete a student |
| `log` | Show the last lines of the log file |
| `ping` | Check the database connection |
| `--help`, `--version` | Show help or the version |

## Add a student

All options are required.

```
$ ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
Student added:
  ID:         1001
  Name:       Ali Yilmaz
  Department: CSE
  E-mail:     ali@school.edu
```

Put values with spaces in quotes: `--name "Ayşe Nur"`.

## List students

```
$ ./sis list
ID    NAME  SURNAME  DEPT  EMAIL
----  ----  -------  ----  ---------------
1001  Ali   Yilmaz   CSE   ali@school.edu
1002  Ayşe  Şahin    EEE   ayse@school.edu

2 student(s)
```

## Update a student

Give the ID and only the fields you want to change.

```
$ ./sis update --id 1001 --email ali.yilmaz@school.edu
Student updated:
  ID:         1001
  Name:       Ali Yilmaz
  Department: CSE
  E-mail:     ali.yilmaz@school.edu
```

## Delete a student

The record is deleted immediately, without a confirmation question.

```
$ ./sis delete --id 1001
Student deleted: 1001 Ali Yilmaz
```

## Input rules

| Field | Rule |
|---|---|
| ID | Number from 1 to 99999999, unique |
| Name, surname | 1-50 characters: letters (Turkish letters included), spaces, `'` and `-` |
| Department | 2-10 letters A-Z or digits, saved in upper case |
| E-mail | Valid address, at most 100 characters, unique, saved in lower case |

## Errors and exit codes

When a command fails, it prints an error and changes nothing in the student table.

```
$ ./sis add --id 1001 --name Can --surname Kaya --dept CSE --email can@school.edu
Error: A student with ID 1001 already exists
```

The exit code can be read with `echo $?` after the command.

| Code | Meaning |
|---|---|
| 0 | Success |
| 1 | Other error, for example the app container is not running |
| 2 | Wrong usage: unknown command or option, or missing value |
| 3 | Student not found |
| 4 | Cannot connect to the database |
| 5 | Database (SQL) error |
| 6 | Invalid input |
| 7 | ID or e-mail already in use |

## Log

```
$ ./sis log --lines 3
2026-12-16 09:03:57 [INFO ] command: sis delete --id 1001
2026-12-16 09:03:57 [INFO ] delete_student 1001: committed
2026-12-16 09:03:57 [INFO ] delete: student 1001 deleted
```

Without `--lines`, the last 20 lines are shown. The log is stored inside the application container, so it starts empty when that container is recreated, for example after `./scripts/stop.sh`. Student data is in the volume and is not affected.
