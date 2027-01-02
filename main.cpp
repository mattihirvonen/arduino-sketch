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
#include <filesystem>


#include <stdio.h>
#include <sys/stat.h>  // for stat(), S_IFREG, S_IFDIR, S_ISDIR()

#include <chrono>      // std::this_thread::sleep_for(100ms);
#include <thread>

#include <windows.h>

#define  SKETCH_ DIRECTORY  "C:\\Users\\mattihirvonen\\AppData\\Local\\arduino\\sketches"
#define  CURRENT_DIRECTORY  "."

#define  BLK_SIZE  4096   // NTFS block size (disk size < 16 TB)
#define  STRLEN    256

using namespace  std;
using namespace  std::filesystem;
using namespace  std::chrono_literals;

/* --------------------------------------------------------------------------------*/

typedef struct
{
    uint64_t    dirSize;
    uint64_t    diskSize;
    uint32_t    blockSize;
    uint32_t    fileCount;
    uint32_t    dirCount;
} dirStat_t;


struct workSpace_t
{
    string  username;    // Current user name
    string  findStr;     // String to find from sketch directory path
    bool    unCase;      // Flag for case insensitive find (eg. grep -i)
//  bool    dirSize;     // Flag to print directory size
    int     sketches;    // Count of all find sketches in "SKETCH_DIRECTORY"
    int     zombies;     // Count of "zombie" sketches
    bool    zList;       // Flag to list only zombie sketches
    //
    string  dirOptions;  // Temp. work space
} workSpace;


struct build_options_t
{
    string sketchLocation;
} build_options;

/* --------------------------------------------------------------------------------*/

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


void init_dirStat( dirStat_t *dirStat )
{
    memset( dirStat, 0, sizeof(dirStat_t) );
    dirStat->blockSize = BLK_SIZE;
}

/*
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
*/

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


bool find_string( const char *path, const std::string& findStr )
{
    char ucPath[STRLEN];
    char ucFind[STRLEN];

    if ( ! findStr.length() ) {     // "findStr" is empty string?
            return true;
    }
    // Trick for gcc -O2 and strncpy() combination
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wstringop-truncation"
    strncpy( ucPath, path,            sizeof(ucPath) );
    strncpy( ucFind, findStr.c_str(), sizeof(ucPath) );
    #pragma GCC diagnostic pop

    if ( workSpace.unCase ) {
        convertToUpper( ucPath );
        convertToUpper( ucFind );
    }
    if ( strstr(ucPath, ucFind) ) {
        return true;
    }
    return false;  // Not found
}


uint32_t calc_diskSize( uint32_t fileSize, uint32_t blockSize )
{
    int blocks   = fileSize / blockSize;
    int remaider = fileSize % blockSize ? blockSize : 0;

    return  blocks * blockSize + remaider;
}

/* --------------------------------------------------------------------------------*/

void print_sketch( const char *sketch, const char *dirPath, dirStat_t *dirStat )
{
    char zombie = is_directory(dirPath) ? ' ' : '*';

    if ( workSpace.zList && (zombie != '*') ) {
         return;
    }
    workSpace.sketches++;
    if ( workSpace.zList && (zombie == '*') ) {
         workSpace.zombies++;
    }
//  float  dirSize = (float) dirStat->dirSize  / 1000000.0;  // [MB]
    float diskSize = (float) dirStat->diskSize / 1000000.0;
    printf( "%s %c%7.3f  %s\n", sketch, zombie, diskSize, dirPath );
}


void print_build_options_info( const std::string& dirPath, const std::string& fileName, dirStat_t *dirStat )
{
    string  build_options_file = dirPath + "/" + fileName;

    // Create an input file stream object named 'file' and open the file.
    ifstream  file( build_options_file );

    if ( ! file.is_open() ) {
        // Print an error message to the standard error
        // stream if the file cannot be opened.
        cerr << "Unable to open file: " << build_options_file << endl;
    }
    char    sketch[STRLEN];    // Construct here sketch directory name (SHA)
    string  line;              // String to read each line of the file.

    // Trick for gcc -O2 and strncpy() combination
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wstringop-truncation"
    strncpy( sketch, build_options_file.c_str(), sizeof(sketch) );  // Convert string to char[]
    pick_sketch( sketch );                                          // Pick one SHA string from text line

    while (getline(file, line)) {
        //   cout << line << endl;
        if ( strstr(line.c_str(), "sketchLocation") ) {
            char path[STRLEN];
            strncpy( path, line.c_str(), sizeof(path) );
            char *c = strstr( path, "C:\\" );
            strcpy( path, c );
            if ( (c = strstr(path,"\"")) ) {
                *c = 0;
            }
            if ( ! find_string(path, workSpace.findStr) ) {
                continue;
            }
            print_sketch( sketch, path, dirStat );
        }
    }
    #pragma GCC diagnostic pop

    // Close the file stream once all lines have been read.
    file.close();
}


uint64_t scan_directory( const std::string& dirPath, dirStat_t *dirStat, int recursionLevel )
{
    string build_options = "build.options.json";

    DIR* dp = opendir(dirPath.c_str());
    if (!dp) {
        std::cerr << "\nError opening directory: " << dirPath << strerror(errno) << '\n';
        return 0;
    }
    if ( recursionLevel == 0 ) {
        init_dirStat( dirStat );
    }
    struct dirent* entry;
    std::string dirPath_name = "";
    while ((entry = readdir(dp)) != nullptr) {
        std::string name(entry->d_name);
        dirPath_name = dirPath + "/" + name;
        if (is_regular_file(dirPath_name))
        {
            struct stat st;
            stat( dirPath_name.c_str(), &st );
        //  if (stat(dirPath_name.c_str(), &st) == 0 && S_ISREG(st.st_mode))
            {
                unsigned  fileSize  = (unsigned)st.st_size;
            //  printf("%s: %u bytes\n", entry->d_name, fileSize);
                dirStat->fileCount += 1;
                dirStat->dirSize   += fileSize;
                dirStat->diskSize  += calc_diskSize( fileSize, dirStat->blockSize );
            }
            if ( strstr(dirPath_name.c_str(), build_options.c_str()) ) {
                workSpace.dirOptions = dirPath;
            }
        }
        else
        {
            if ( strstr(dirPath_name.c_str(), "/.") == 0 )
            {
            //  std::cout << "#" << dirPath_name << "#" << " (directory)\n\n";
                scan_directory( dirPath_name, dirStat, recursionLevel+1 );
                dirStat->dirCount += 1;
            }
        }
    }
    closedir(dp);

    if ( ! recursionLevel ) {
    //  cout << " - dirOptions: " <<  workSpace.dirOptions << endl;
        print_build_options_info( workSpace.dirOptions, build_options, dirStat );
    }
    return dirStat->dirSize;
}

/* --------------------------------------------------------------------------------*/

void help( char *arg0 )
{
    cout << endl;
    cout << "Usage: " << arg0 << " [-h] [-u username] [-i] [-f text]" << endl;
    cout << "Where:"                                                  << endl;
    cout << endl;
    cout << "  -h                 This help"                          << endl;
    cout << "  -u username        Switch \"username\""                << endl;
    cout << "  -f text            Find \"text\" from path"            << endl;
    cout << "  -i                 Case insensive flag for find"       << endl;
    cout << "  -z                 List only zombie project sketces"   << endl;
    cout << endl;
    exit( 0 );
}

int command_options( int argc, char *argv[] )
{
    int opt;
    while ((opt = getopt(argc, argv, "hif:u:z")) != -1) {
        switch (opt) {
            case 'h':
                help( argv[0] );
                break;
            case 'z':
                workSpace.zList = true;
                break;
            case 'i':
                workSpace.unCase = true;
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
        std::cout << "Non-option argument: " << argv[i] << endl;
    }
    return 0;
}


int main( int argc, char *argv[] )
{
    get_username();
    if ( command_options(argc, argv) ) {
        return 1;
    }
    if ( workSpace.unCase ) {
        std::transform( workSpace.findStr.begin(), workSpace.findStr.end(), workSpace.findStr.begin(), ::toupper );
    }
    std::string  sketches = "C:\\Users\\" + workSpace.username + "\\AppData\\Local\\arduino\\sketches";

    dirStat_t  dirStat;
    init_dirStat( &dirStat );

    #if 1
    scan_directory( sketches, &dirStat, -1 );
    #else
    sketches =  "C:\\tmp";
    scan_directory( sketches, &dirStat,  0 );
    cout << endl;
    cout << "- dir : " << sketches         << " : " << dirStat.fileCount << endl;
    cout << "- koko: " << dirStat.dirSize  << " : " << dirStat.diskSize  << endl;
    #endif

    std::cout << "\n" << "Status (zombies/sketches): " << workSpace.zombies << " of " << workSpace.sketches << endl;
    return 0;
}
