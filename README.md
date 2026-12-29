# Arduino Sketch Scanner

This project is command line utility to scan and list "hidden zombie" Arduino IDE/CLI
projects from Windows PC's hard disk. Directory tree to scan is

- C:\\Users\\**username**\\AppData\\Local\\arduino\\sketches\\

There are Arduino projects as cryptic long hex SHA string sub directory names.
**"sketches"**" directory can contain a lot of garbage data about deleted / removed Arduino projects.
Project's' data like original source directory path read from **"build.options.json"** file.

This project is
- built using CodeBlocks (v25.03) with bundled MinGW compiler tools.
- built using compiler tool's default C++17 standard setting.

Usage: *arduino-sketch.exe [-u username]*

Where
- **-u username** allow to select other than PC's default username
