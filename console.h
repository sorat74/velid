#include <iostream>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <map>
#include <ctime>
#include <thread>
#include <sstream>
#include <chrono>
#include <mutex>
#include <climits>
#include <random>

using namespace std;

const int CONSOLE_LEVEL__FINE = 0;
const int CONSOLE_LEVEL__INFO = 1;
const int CONSOLE_LEVEL__WARN = 2;

class Console {
	public:
	void log (string message, int level) {
		cout<<message<<endl;
	}
	
	void warn (string message) {
		log(message, CONSOLE_LEVEL__WARN);
	}
} console;
