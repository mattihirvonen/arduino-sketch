# Arduino Sketch Scanner

This project is command line utility to scan and list "hidden zombie" Arduino IDE/CLI
projects from Windows PC's hard disk. Directory tree to scan is

- C:\\Users\\**username**\\AppData\\Local\\arduino\\sketches\\

There are Arduino projects as cryptic long hex SHA string sub directory names.
**"sketches"**" directory can contain a lot of garbage data about deleted / removed Arduino projects.
Project's' data like original source directory path read from **"build.options.json"** files *sketchLocation*.
Application marks with aterix '*' zombie projects which source directory do not exist any more.

This project is
- built using CodeBlocks (v25.03) with bundled MinGW compiler tools (v14.2.0).
- built using compiler tool's default C++17 setting.

Usage: *arduino-sketch.exe [-u username] [-i ] [-f findtext]*

Where
- **-f findtext** print only lines containing case sensitive *findtext* (eg. grep)
- **-i** ignore case in find (eg. grep -i)
- **-u username** allow to select other than PC's default username


### CodeBlocks
CodeBlocks download and no installation setup to PC (take about 1.5 GB of PC disk space):

- https://www.codeblocks.org/downloads/binaries/
- codeblocks-25.03mingw-nosetup.zip
- Setup desktop shortcut to **codeblocks.exe**
- Setup **Start in** directory to where *codeblocks.exe* locates

Borland C++ 5.02 is handy tool with integrated debugger and some library functions like KbHit() and gotoxy().
Here we use GNU compiler tool chain (MinGW) for better compatibility later to Linux world build.

CodeBlocks

- is written native C and is light weight to use in less power full PC or virtual machine.
- IDE have also debugger
- is available also into Linux.


### Suggested Companion Tools

- https://git-scm.com/install/windows  (work also with github projects)
- https://www.sourcetreeapp.com  (work also with github projects - more handy than *git gui* command)
- https://github.com/apps/desktop (easy way to save private projects or publish projects in github)
- JetBrains: jIDEA and PyCharm (best visual compare for GIT commits and branches)
- Visual Studio Code + many plugins like PIOARDUINO (Swiss Army Knife editor / IDE tool for almost everything)


### Referances

-https://electricalflux.com/mcu-general/arduino-sketchbook-structure-ide-path-management

