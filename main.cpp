/**
* @author andrea sorato
* velid - velid.pro - new paradigm programming language
*/
#define VERSION "0.13.0"
#define DEVELOPER
//#define LOGGER__TOLERANCE LEVEL__WARN
#define LOGGER__TOLERANCE LEVEL__FINEST
#define LOGGER__THREAD_FILTER "-1"

#include <iostream>
#include <cstdlib>
#include <vector>
#include <vector>
#include <map>
#include <ctime>
#include <thread>
#include <sstream>
#include <chrono>
#include <mutex>
#include <climits>
#include <random>
#include <algorithm> 
#include <csignal>
using namespace std;

#include "utils.h"
#include "global.h"
#include "logger.h"
#include "alert.h"
#include "object.h"
map<string,int> objcts; //mapping objects during compilation
#include "environment.h"
#include "console.h"
map<string,int> reg__libraries;

struct threadbox {
	thread* threadptr = NULL;
	int state = 0;
	int counter = 0;
};
const int THREAD_STATE__ACTIVE = 0;
const int THREAD_STATE__PENDING_STOP = 1;
const int THREAD_STATE__STOPPED = 2;

map<int,threadbox> threadspool;
bool firstinclusion = true;
recursive_mutex mutex__thread;
vector<string> STD_LIBS = {"string", "math"};

#include "general.h"
#include "keywords.h"
void attach (string, string, bool, bool, bool);
#include "run.h"

vector<string> code;
#include "parser.h"
#include "compile.h"

struct env;

int main (int nargs, char* args[]) {
	

	log("BOOT");
	string root_file = "main.vld";
	vector<string> coreargs;
	vector<object*> cmdpars; //cmd params passed inside velid vm (they eventually can be used)
	string arglist = "";

	if (nargs == 0) {
		return 1;
	}

	if (nargs == 1) {
		log("main.vld chose as root (1)");
		goto START;
	}

	if ((string)args[1] == "--version") {
		cout << "Velid - Velid.pro - new paradigm programming language - Version "<<VERSION<<endl;
		return 0;
	}

	for (int i=0; i<nargs; i++) {
		DEBUG |= (string)args[i] == "--debug"; //enable logs for debugging (only in DEV compiled version)
		DRY |= (string)args[i] == "--dry"; //run without writing to files
		COMP |= (string)args[i] == "--compile"; //just compile and check for errors
		COMP |= (string)args[i] == "--alt"; //just compile and check for errors (same as --compile)
		IDEBUG |= (string)args[i] == "--idebug"; //enable step by step debug (only in DEV compiled version)
		LIGHT |= (string)args[i] == "--light"; //disable automatic inclusion of standard libraries
		CLI |= (string)args[i] == "--cli"; //run velid cli
		HELP |= (string)args[i] == "--help"; // manual
#ifdef DEVELOPER		
		LENS |= (string)args[i] == "--lens"; //in case of memory error, try (even though it's undefined behaviour \
												to read the unstable memory object
#endif
	}

	if (DEBUG) DEFAULT__LOGGER__TOLERANCE = LOGGER__TOLERANCE;

	if (HELP) {
		cout << "Velid - Velid.pro - new paradigm programming language - Version "<<VERSION<<endl;
		cout << "--debug : enable logs for debugging (only in DEV compiled version)" << endl;
		cout << "--dry : run without writing to files" << endl;
		cout << "--compile : just compile and check for errors" << endl;
		cout << "--alt : just compile and check for errors (same as --compile)" << endl;
		cout << "--idebug : enable step by step debug (only in DEV compiled version)" << endl;
		cout << "--light : disable automatic inclusion of standard libraries" << endl;
		cout << "--cli : run velid cli" << endl;
		cout << "--help : manual" << endl;
		return 0;	
	}

	//remove mode cmd params
	for (int i=0; i<nargs; i++)
		if (!stw((string)args[i],"--"))
			coreargs.push_back((string)args[i]);

	// there were more params, but without --<param>s no root file was specified: main.vld set as root
	if (coreargs.size() == 1) {
		log("main.vld chose as root (2)");
		goto START;
	}

	root_file = coreargs[1];
	log("Set root as : " + root_file);

	START:
	log("START");

	for (int i=0; i<nargs; i++)
		cmdpars.emplace_back(new object((string)args[i]));

	for (int i=0; i<nargs; i++) arglist += (string)args[i] + " ";
	log("ARGS: " + arglist);

	UNDEFINED = put_obj("undefined","undefined");
	UNDEFINED->native = true;
	flog("Created native object UNDEFINED " + streamstring(UNDEFINED));
	for (auto l : native_functions) {
		object* f = put_obj(l,new object("", (string)"noreg"));
		functor fn;
		fn.a = -2;
		fn.b = -2;
		fn.function_name = l;
		f->fn = fn;
		f->native = true;
	}

	if (CLI) {
		string line;
		cout<<"Velid CLI. CTRL + C to exit\n";
		int count = 0;
				
		auto signal_handler = [](int signal) {
		    if (signal == SIGINT) {
		        std::cout << "Received SIGINT, ignoring 'Ctrl+C' and preventing exit.\n";
		    }
		};
		
		signal(SIGINT, signal_handler);

		do {
			count++;
			cout<<"> ";
			getline(cin, line);
			if (line == "") {
				continue;	
			}
			
			attach(line, "root_" + to_string(count), false, false, true);
			
			functor root_functor = find_obj("root_" + to_string(count)).first->fn;
			object* cmdparsbox = new object(cmdpars);
			object* final_return = run(code, root_functor, cmdparsbox, 0, vector<env>{}, false).returning;
			
		} while (true);
	}

	log("******************************************** BUILD ********************************************");

	const string ROOT_NAME = "root";

	if (!LIGHT) { // including std libraries
		for (auto i : STD_LIBS)
			reg__libraries[i] = 1;
	}

	attach(root_file, ROOT_NAME, true, false, false);
	log_objects();

	if (COMP) {
		cout<<"End of pseudo-compilation"<<endl;
		return 0;
	}

	log("********************************************  RUN  ********************************************");
	functor root_functor = find_obj("root").first->fn;
	object* cmdparsbox = new object(cmdpars);
	object* final_return = run(code, root_functor, cmdparsbox, 0, vector<env>{}, false).returning;

//	cout<<"Waiting end\n";
	WAIT_END:
//	cout<<"LOCKE"<<endl;
	mutex__thread.lock();
	if (!threadspool.empty()) {
		mutex__thread.unlock();
		log_threads();
//		cout<<"UNLOCKE"<<endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		goto WAIT_END;
	}
	else {
		mutex__thread.unlock();
//		cout<<"UNLOCKE"<<endl;
	}
			
	log("********************************************  EOR  ********************************************");
	log_threads();
	
	log("Damping final return objects");
	damp(final_return);
	
	log("Damping initial params objects");
//	for (auto& l : cmdpars) damp(l);
	damp(cmdparsbox);
	
	log("Deleting native functions' objects");
	for (auto l : native_functions) {
		delete o[l].stack.back(); //native functions objects in heap have 1/1 name-object association
		o.erase(l);
	}
	
	log("Deleting static objects");
	for (auto it = o.begin(); it != o.end(); ) {
		if (!it->second.isstatic) {
			++it; continue;
		}
		flog("To delete static: " + it->first);
		delete it->second.stack.back();
		it = o.erase(it);
	}
	
	
	damp_set("","");
	slog("Deleting undefined " + streamstring(UNDEFINED));
	delete UNDEFINED; //must be manually deleted as object since damp deletion is prevented by default since it's a native element
					  //must be deleted after damp_set("","") otherwise referece error
	slog("End of deleting undefined");		
	log("END");
	
	log_objects();
	log_reg_objects();
	
	log("QUIT");
	
	return 0;
}

