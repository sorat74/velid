bool DEBUG = false; // enable debug mode (only in DEV compiled)
bool IDEBUG = false; // enable step by step debug (only in DEV compiled)

bool DRY = false; // disable any file write for safety reasons
bool COMP = false; // just compile, do not execute
const long CODE_MAX_SIZE = 2097152; //max length of all code (every library included)

bool LIGHT = false; // disable automatic inclusion of standard libraries

bool LENS = false; //in case of memory error, try (even though it's undefined behaviour \
					to read the unstable memory object
bool CLI = false;
bool HELP = false;
