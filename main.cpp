#include <iostream>
#include <string>      // C++ string ops.
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <cstring>
#include <unistd.h>    // getopt()
#include <fstream>
#include <algorithm>   // for std::transform
#include <cctype>      // for std::toupper
#include <ctype.h>     // Required for toupper()

#include <stdio.h>
#include <sys/stat.h>  // for stat(), S_IFREG, S_IFDIR, S_ISDIR()

#include <chrono>      // std::this_thread::sleep_for(100ms);
#include <thread>

#define  SKETCH_ DIRECTORY  "C:\\Users\\mattihirvonen\\AppData\\Local\\arduino\\sketches"
#define  CURRENT_DIRECTORY  "."

#define  STRLEN  256

using namespace std;
using namespace std::chrono_literals;


struct workSpace_t
{
    string  username;    // Current user name
    string  findStr;     // String to find from sketch directory path
    bool    uncase;      // Flag for case insensitive find (eg. grep -i)
    int     sketches;    // Count of all find sketches in "SKETCH_DIRECTORY"
    int     zombies;     // Count of "zombie" sketches
} workSpace;


struct build_options_t
{
    string sketchLocation;
} build_options;


bool is_regular_file( const std::string& path )
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return false;
    return (st.st_mode & S_IFREG) != 0;
}


bool is_directory( const std::string& path )
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return false;
    return (st.st_mode & S_IFDIR) != 0;
}


void convertToUpper( char str[] )
{
    int i = 0;
    while (str[i] != '\0') {
        str[i] = toupper((unsigned char)str[i]); // Convert to uppercase
        i++;
    }
}


char *pick_sketch( char *sketch )
{
    char *c = strstr(sketch, "build.options.json");
    if (  c )
    {
         c--;
        *c = 0;                     // Truncate off filename
         c = strstr(sketch, "/");   // WINDOWS: Find sketch name from path
         strcpy(sketch, c+1);       // Copy only sketch directory name
    }
    return c;
}


// Trick for gcc -O2 and strncpy() combination
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-truncation"
bool find_string( const char *path, const std::string& findStr )
{
    char ucPath[STRLEN];

    if ( ! findStr.length() ) {     // "findStr" is empty string?
            return true;
    }
    strncpy( ucPath, path, sizeof(ucPath) );
    if ( workSpace.uncase ) {
        convertToUpper( ucPath );
    }
    if ( strstr(ucPath, workSpace.findStr.c_str()) ) {
        return true;
    }
    return false;  // Not found
}
#pragma GCC diagnostic pop


void print_sketch( const char *sketch, const char *path )
{
    string zombie;
    workSpace.sketches++;
    if ( ! is_directory(path) ) {
        zombie = " * ";
        workSpace.zombies++;
    }
    else {
        zombie = "   ";
    }
    cout << sketch << zombie << path << "\n";
}


void print_build_options( const std::string& dir_path, const std::string& build_options )
{
    string  build_options_file = dir_path + "/" + build_options;

    // Create an input file stream object named 'file' and open the file.
    ifstream  file( build_options_file );

    if (file.is_open())
    {
        string   line;              // String to store each line of the file.
        char     sketch[STRLEN];    // Construct here sketch directory name (SHA)

        // Trick for gcc -O2 and strncpy() combination
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wstringop-truncation"
        strncpy( sketch, build_options_file.c_str(), sizeof(sketch) );  // Pick one line from text file
        pick_sketch( sketch );                                          // Pick one SHA string from line

        while (getline(file, line)) {
            //   cout << line << endl;
            if ( strstr(line.c_str(), "sketchLocation") ) {
                char path[STRLEN];
                strncpy( path, line.c_str(), sizeof(path) );
                char *c = strstr( path, "C:\\" );
                strcpy( path, c );

                if ( ! find_string(path, workSpace.findStr) ) {
                    continue;
                }
                print_sketch( sketch, path );
            }
        }
        #pragma GCC diagnostic pop

        // Close the file stream once all lines have been read.
        file.close();
    }
    else {
        // Print an error message to the standard error
        // stream if the file cannot be opened.
        cerr << "Unable to open file!" << endl;
    }
}


void scan_directory( const std::string& dir_path )
{
    DIR* dp = opendir(dir_path.c_str());
    if (!dp) {
        std::cerr << "\nError opening directory: " << dir_path << strerror(errno) << '\n';
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dp)) != nullptr) {
        std::string name(entry->d_name);
        std::string dirpath_name = dir_path + "/" + name;
        if (is_regular_file(dirpath_name))
        {
            string build_options = "build.options.json";
            if ( strstr(dirpath_name.c_str(), build_options.c_str()) ) {
            //  std::cout << dirpath_name << " (file)\n";
                print_build_options( dir_path, build_options );
            }
        }
        else
        {
            if ( strstr(dirpath_name.c_str(), "/.") == 0 )
            {
            //  std::cout << "#" << dirpath_name << "#" << " (directory)\n\n";
                scan_directory( dirpath_name );
            }
        }
    }
    closedir(dp);
}


int command_options( int argc, char *argv[] )
{
    int opt;
    while ((opt = getopt(argc, argv, "if:u:")) != -1) {
        switch (opt) {
            case 'i':
                workSpace.uncase = true;
                break;
            case 'f':
                workSpace.findStr = optarg;
                break;
            case 'u':
                workSpace.username = optarg;
                break;
            default:
                std::cerr << "Unknown option\n";
                return 1;
        }
    }
    // Remaining non-option arguments
    for (int i = optind; i < argc; i++) {
        std::cout << "Non-option argument: " << argv[i] << "\n";
    }
    return 0;
}


#include <windows.h>
#include <Lmcons.h>  // for UNLEN

int get_username( void )
{
    TCHAR UserName[UNLEN + 1];  // UNLEN is max length defined in Lmcons.h
    DWORD size = UNLEN + 1;

    if (GetUserName(UserName, &size)) {
    //  std::wcout << L"Hello, " << UserName << L"!\\n";
        workSpace.username = UserName;
    } else {
        std::wcout << L"Unable to get username.\n";
    }
    return 0;
}


int main( int argc, char *argv[] )
{
    get_username();
    command_options( argc, argv );

    if ( workSpace.uncase ) {
        std::transform( workSpace.findStr.begin(), workSpace.findStr.end(), workSpace.findStr.begin(), ::toupper );
    }
    std::string  sketches = "C:\\Users\\" + workSpace.username + "\\AppData\\Local\\arduino\\sketches";

    scan_directory( sketches );
    std::cout << "\n" << "Status (zombies/sketches): " << workSpace.zombies << " of " << workSpace.sketches << "\n";
    return 0;
}
