#include <iostream>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <map>
#include <ctime>
#include <thread>
#include <sstream>
#include <chrono>
//#include <iomanip>
#include <mutex>
//#include <typeinfo>

using namespace std;

recursive_mutex mutex__logger;

/* log functions are disabled if DEVELOPER is not defined */

int logcounter = 0;

const int LEVEL__FINEST = 0;
const int LEVEL__FINER = 1;
const int LEVEL__FINE = 2;
const int LEVEL__INFO = 3;
const int LEVEL__WARN = 4;

//specify LOGGER__TOLERANCE otherwise it's put as LEVEL__WARN by default
int DEFAULT__LOGGER__TOLERANCE = LEVEL__WARN;

#ifdef LOGGER_THREAD_FILTER
#else
	#define LOGGER_THREAD_FILTER "-1"
#endif

inline void spacelog() {
#ifdef DEVELOPER
	if (DEBUG) cout<<endl;
#endif
}

inline void log (string message, int level) {

	lock_guard <recursive_mutex> logger_guard(mutex__logger);

	logcounter++;
	
#ifdef DEVELOPER		
	if (level < DEFAULT__LOGGER__TOLERANCE) return;
	std::thread::id this_id = std::this_thread::get_id();
	
	if (LOGGER_THREAD_FILTER != "-1")
		if (streamstring(this_id) != LOGGER_THREAD_FILTER) return;
	
//	stringstream ss;
//	ss << this_id;
//	int id = stoi(ss.str());
//	if (id != 2) return;
	cout<<pad_spaces_right(to_string(logcounter),3)<<"  ";
	cout<<"["<<this_id<<"] "<<message<<endl;
#endif
}

/* force log even though DEBUG mode is off */
inline void log (string message) {
#ifdef DEVELOPER
	log(message, LEVEL__INFO);
#endif	
}

inline void flog (string message) {
#ifdef DEVELOPER
	log(message, LEVEL__FINE);
#endif
}

inline void rlog (string message) {
#ifdef DEVELOPER
	log(message, LEVEL__FINER);
#endif
}

inline void slog (string message) {
#ifdef DEVELOPER
	log(message, LEVEL__FINEST);
#endif
}

inline void wlog (string message) {
#ifdef DEVELOPER
	log(message, LEVEL__WARN);
#endif	
}
