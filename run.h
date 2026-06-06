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

struct run_exit {
	object* returning;
	int exitcode = -1;
};

const int EXIT__STANDARD = 0;
const int EXIT__THREAD = 1;
const int EXIT__BREAK = 2;
const int EXIT__SUPER = 3;
const int EXIT__QUIT = 9;
const int EXIT__EXIT = 10;

recursive_mutex mutex__action;

run_exit run (
	vector<string>&, //code
	functor, //borders
	object*, //params 
	int, //threaded 
	stacktrace, 
	bool //pre
);

object*& tfind_obj (string, stacktrace);
object*& tfind_obj (string, stacktrace, bool);
map<string, pile>::iterator tfind_pile (string, stacktrace);

#include "nativemethods.h"
#include "context.h"

inline void next(int& j) {
	mutex__action.unlock();
	j++;
	slog("---------------------------------> UNLOCK");
}

/** runs a function or a environmental block (if body, for body, etc.) */
run_exit run_ (vector<string>& cd, functor bor, object* params,
	stacktrace sttr, 
	bool pre,
	Iterator* it
) {
	run_exit re;
	re.returning = { UNDEFINED };
	re.exitcode = EXIT__STANDARD;
	
//	if (params.size() > 0) cout<<"[[["<<params[0]<<endl;
	
	log("Starting run... [" + to_string(bor.a) + ":" + to_string(bor.b) + "]   (pre = " + to_string(pre) + ")");
	log("Run for function name: '" + bor.function_name + "'");
	vector<object*> w;
//	vector<object*> acc;
	vector<vector<object*>> accS;
	int& a = bor.a;
	int& b = bor.b;
	bool polish = false; //pending polish
	
	int threadid = getCurrentThreadId();


//	for (auto& l : params) cout<<"NAME for "<<l->str()<<": "<<l->name<<endl;

	auto pol = [&w, &polish](){ // polish procedure
		if (!polish) return;
		
		polish = false;
		
		string cursor = ""; //just for debug cout << visualization
		for (auto& l : w) cursor += streamstring(l) + " ";
		log("Polishing cursor " + cursor + "...");
		
		for (auto& l : w) damp(l);
		w.clear();
	};
	
	auto multipleFlush = [&](vector<string> from, vector<string> to){
		cout<<"Flushing from "<<vector_to_string(from, true)<<" to "<<vector_to_string(to, true)<<endl;
	};
	

//	cout<<"< ";	
//	for (auto&& i : params) cout<<i<<"-"<<(i == NULL ? "NULL" : streamstring(i))<<" ";
//	cout<<" >\n";
//	cout<<"{ ";
//	for (auto&& i : tutor) cout<<i<<"-"<<(i == NULL ? "NULL" : *i)<<" ";
//	cout<<"}\n";
	
	bool mode__fallback = false;
	bool mode__skip = false;
	bool mode__equal = false;
//	bool mode__destructuring = false;
//	vector<string> pipedestructurer;

	log("Spanning [" +cd[a]+" : "+cd[b]+"] = ["+to_string(a)+" : "+to_string(b)+"]");

//			cout<<"LOCKG\n";
	mutex__thread.lock();
	auto target = threadspool.find(threadid);
	mutex__thread.unlock();
//			cout<<"UNLOCKG\n";

	if (threadid != -1) {
		target->second.counter++;
//		cout<<"COUNTER UP at "<<target->second.counter<<endl;
	}

	for (int j=a+1; j+1<=b; next(j)) {

		if (threadid != -1) {
			if (target->second.state == THREAD_STATE__PENDING_STOP) {
//				cout<<("DETECTED THREAD FLAG in thread of " + bor.function_name)<<endl;
				target->second.state = THREAD_STATE__STOPPED;
				re.exitcode = EXIT__THREAD;
//				cout<<("Short circuiting...")<<endl;
				polish = true;
				pol();

				goto RESUME;	
			}
		}
		
		//every action is atomically done to ensure thread safety
		slog("---------------------------------> LOCK");
		
		
		mutex__action.lock();
		
		string& i = cd[j];
#ifdef DEVELOPER
		if (DEBUG) cout<<endl;
		
		if (IDEBUG) {
			string idebug;
			getline(cin,idebug);	
			if (!DEBUG) cout<<("::::: " + i + " [" + to_string(j) + "]")<<endl;
		}
#endif
//		log_objects();
		log("::::: " + i + " [" + to_string(j) + "]");
		
		switch (i[0]) {
			case '*': {
				log("Letting");
				string variable_name = unprefix(i) + (!pre
					? ("." + thread_tag())
					: (string)"")
				;
				auto x = put_obj(variable_name, (string)"");
				
				if (pre) { //in pre case no worry of async
					o[variable_name].isstatic = true;
				}
				
					// MODE DESTRUCTURING
//					pipedestructurer.push_back(variable_name);
//					cout<<"Pending destructurer: "<<vector_to_string(pipedestructurer, true)<<endl;

				log_objects();
				break; }

			case '-':
				if (i == "--") {
					polish = true;
					pol();
					break;	
				}
				
				if (i == "-break") {
					if (it == NULL) break; //if not in a loop, does nothing anything
					
					re.exitcode = EXIT__BREAK;
					mutex__action.unlock(); //ragionarci
					goto RESUME;
					break;
				}
				if (i == "-superreturn") {
					re.exitcode = EXIT__SUPER;
					for (auto& l : w) damp(l); //damping cursor since then an immediate superreturn is done

					mutex__action.unlock(); //ragionarci
					goto RESUME;
					break;
				}
				if (i == "-continue") {
					// TODO
					break;	
				}
				if (i == "-while") {
					object* cond = w[0];
					j++;
					
					object* lam = new object("");
					lam->fn.a = j;
					lam->fn.function_name = unprefix(cd[j]);
					j = go_to_close_bracket(j,cd);
					lam->fn.b = j;
					
					run_exit exit_cond;
					run_exit exit_lamb;

					int count = 0;
					do {
//						cout << "--------- " << count << endl;
						count++;
						emp(params);
						mutex__action.unlock();
//						cout << cond->str() << endl;
	
						bool functioncond = w[0]->is_function();
	
						if (functioncond)
							exit_cond = run_(cd, cond->fn, params, sttr, false, NULL);
						else
							exit_cond.returning = w[0];
							
						mutex__action.lock();
//						cout << "exit_cond: " << exit_cond.returning->str() << endl;
						
						bool isundefined = false;
						if (exit_cond.returning == UNDEFINED) isundefined = true;
						string str_exit_cond = exit_cond.returning->str();
						
						if (functioncond) 
							damp(exit_cond.returning);
							
						if (str_exit_cond == "0" or str_exit_cond == "" or isundefined) {
							break;
						}
						
						emp(params);
						mutex__action.unlock();
//						cout << lam->str() << endl;
						Iterator* itt = new Iterator(new object(""), -1, NULLO);
						exit_lamb = run_(cd, lam->fn, params, sttr, false, itt);
						mutex__action.lock();
						damp(exit_lamb.returning);
						
						cout << ">> " << exit_lamb.exitcode << endl;
						if (exit_lamb.exitcode != EXIT__STANDARD) break;
					} while (true);
					
					delete lam;
					break;
				}
				if (i == "-for") {
					log("For");
					j++;
		
					object* lam = new object("");
					lam->fn.a = j;
					lam->fn.function_name = unprefix(cd[j]);
					j = go_to_close_bracket(j,cd);
					lam->fn.b = j;
		
					int n_times = 0;
					if (w.size() > 0 and w[0]->is_simple_value() and is_number(w[0]->value))
						n_times = stoi(w[0]->value);
					
					
					int eject = 0;
					for (int l=0; l<n_times; l++) {
						// !!! N.B.: emp is done to params since it's used run_ and not run for this -for case
						emp(params);
						
						object* proitrtr = new object(to_string(l));
						Iterator* itrtr = new Iterator(proitrtr, l, NULLO);
						
//						itrtr->print();
						
						mutex__action.unlock();
						run_exit exit = run_(cd, lam->fn, params, sttr, false, itrtr);
						damp(exit.returning);
						int eject = exit.exitcode;
						mutex__action.lock();
						damp(itrtr);

						if (eject == EXIT__SUPER) {
							delete lam;
							goto RESUME;
						}
						if (eject != EXIT__STANDARD) {
//							cout<<"got eject at "<<this_thread::get_id()<<endl;
							break;
						}
					}
					
		
					delete lam;
					
					polish = true; //force later polish
					pol(); // all methods at the end polish the cursor leaving the place to their result
					
					if (eject != 0) {
						re.exitcode = eject;
//						cout<<("For Short circuiting...")<<endl;
						mutex__action.unlock();
						goto RESUME;
					}
					
					break; //switch	
				}
				if (i == "-map") {
					log("Map");
					j++;
		
					object* lam = new object("");
					lam->fn.a = j;
					lam->fn.function_name = unprefix(cd[j]);
					j = go_to_close_bracket(j,cd);
					lam->fn.b = j;
					
					vector<object*> nw;
					
					if (w.size() > 1) w = {new object(w)};
					
					vector<object*> entries = !w[0]->sub.empty()
						? getEntries(w[0]->sub, true)
						: charVector(w[0]->value, true);
						
					
					for (int indx=0; indx<entries.size(); indx++) {
						
						auto& entry = entries[indx];
						
						mutex__action.unlock();
//							
							Iterator* mapIterator = new Iterator(entry, indx, entries);
//							mapIterator->print();
							
							emp(params);
							object* r = run_(cd, lam->fn, params, sttr, false, mapIterator).returning;
//							
							for (auto& l : entries) damp(l); //why is this needed and why is not needed damp(it->it) ?
						
							
						mutex__action.lock();
						nw.emplace_back(r);
					}
					
					for (auto& l : entries) damp(l);	

					
					delete lam;
					
					polish = true;
					pol();
					w = {new object(nw)};
					
					break;
				}
				
			if (true) { 
				// why not above? we avoid packing and depacking fro native functions since it's manage natively
				if (w.empty()) w.emplace_back(UNDEFINED);
				w = { new object(w) };
			}
			case THREADCHAR: {				
				string attribute = string(1,i[0]);
				log("Method " + (attribute == (string)"<" ? "thread" : (string)"") + "applied on: " + object_vector_to_string(w));
				
				string ui = unprefix(i);
				
				object* ob = tfind_obj(ui, sttr);
				functor brd = ob->fn;

				mutex__action.unlock();
				vector<object*> r = brd.a == -2 // flag to discern native functions
					? vector<object*>{ invoke_native_method(ui, w[0], j,	cd, sttr, pre) }
					: vector<object*>{ run(cd, brd, w[0], (attribute == "<" and !pre )? 1 : 0, sttr, pre).returning };
				mutex__action.lock();

				polish = true; //force later polish
				pol(); // all methods at the end polish the cursor leaving the place to their result
				w = r;
				//objects which were abrad are now accessible from the caller function too
//				for (auto l : w) emp(l); //wrong?!
				
				} break;
				
			case '$': {
				pol();
				object* filled;
				object* filler;
				if (i == "$" and cd[j+1][0] == '{') { //lambda key case
					int a = j+1;
					int b = go_to_close_bracket(j+1,cd);
					log("Lambda key: " + to_string(a) + " : " + to_string(b)); 
						
					functor br;
					br.a = a;
					br.b = b;
					br.function_name = unprefix(cd[j+1]);
						
					emp(params);
					if (it != NULL) emp(it);
					object* key = run_(cd, br, params, sttr, false, it).returning;
					
					log("stringedkey -------------> " + key->str());
					filled = getReference(key->str(), sttr, params, it, filler, false, false, w);
					
					damp(key);
					j = b;	
				}
				else
				{
					string ui = unprefix(i);
	//				cout<<"####"<<params[0]<<endl;
					filled = getReference(ui, sttr, params, it, filler, false, false, w);
				} 
				w.emplace_back(filled);
				} continue;
				
			case '%': {
				pol();
				object* filled;
				object* filler;
				string ui = unprefix(i);
//				cout<<"####"<<params[0]<<endl;
				filled = getContext(ui, sttr, params, it, filler, false, false, w);
				w.emplace_back(filled);
				} continue;
			
			case REFCHAR: {
				object* key = tfind_obj(unprefix(i), sttr, true);
				emp(key);
				object* obj = w.size() == 1 ? new object("") : w[0];
				
				bool already = false;
				if (obj->sub.find(key) != obj->sub.end()) { // entry replace
					damp(obj->sub[key]);
					already = true;
				}
				
				obj->sub[key] = w.back();
				if (already) damp(key);
				
				w[0] = obj;
				w = { w[0] }; // the new fields are removed since are already inside the pack
				} continue;
			
			case '@': {
				object* key = NULL;
				
				if (i == "@" and cd[j+1][0] == '{') //lambda key case
				{
					int a = j+1;
					int b = go_to_close_bracket(j+1,cd);
					log("Lambda key: " + to_string(a) + " : " + to_string(b)); 
						
					functor br;
					br.a = a;
					br.b = b;
					br.function_name = unprefix(cd[j+1]);
						
					emp(params);
					if (it != NULL) emp(it);
					key = run_(cd, br, params, sttr, false, it).returning;
						
					log("stringedkey -------------> " + key->str());
					
					j = b;
				}
				else
				key = new object(is_quoted(unprefix(i)) ? unquote(unprefix(i)) : unprefix(i));
				
				object* obj = w.size() == 1 ? new object("") : w[0];
				
				bool already = false;
				if (obj->sub.find(key) != obj->sub.end()) { // entry replace
					damp(obj->sub[key]);
					already = true;
				}
				
				obj->sub[key] = w.back();
				if (already) damp(key);
				
				w[0] = obj;
				w = { w[0] }; // the new fields are removed since are already inside the pack
				} continue;				
			
			case '.':  if (i == "...") {
				
					vector<object*> v = getValues(w[0], true);
					
					polish = true; //force later polish
					pol();
					
					for (auto& l : v)
						w.emplace_back(l);
					
					continue;
					
				} else {

					if (cd[j+1][0] == '{') {
					
						int a = j+1;
						int b = go_to_close_bracket(j+1,cd);
						log("Lambda sub: " + to_string(a) + " : " + to_string(b)); 
						
						functor br;
						br.a = a;
						br.b = b;
						br.function_name = unprefix(cd[j+1]);
						
						emp(params);
						if (it != NULL) emp(it);
						object* stringedsubkey = run_(cd, br, params, sttr, false, it).returning;
						
						log("stringedsubkey -------------> " + stringedsubkey->str());
						
						flog("Finding Sub (B)");
							object* r = getSub(w.back(), stringedsubkey->str(), false).first; //reference is caneled since object* (and not object*&)
							flog("Found: " + r->str());
							emp(r); //the target will be emp. since then it wil be in the cursor (like it was cited)
				
							damp(w.back()); //w.back will be replaced with r
							w.back() = r;
							
							// skip all the .a .b .c part since it's already undefined TBA	
						
						j = b;
						
						damp(stringedsubkey);
					} else {

						flog("Finding Sub (A)");
							object* r = getSub(w.back(), unprefix(i), false).first; //reference is caneled since object* (and not object*&)
							flog("Found: " + r->str());
							emp(r); //the target will be emp. since then it wil be in the cursor (like it was cited)
				
							damp(w.back()); //w.back will be replaced with r
							w.back() = r;
							
							// skip all the .a .b .c part since it's already undefined TBA	
					}

				} continue;
			
			case '?': {
				
				if (i == "??") {
					if (w.size() == 0 or w.back() == UNDEFINED)
						mode__fallback = true;
					else mode__skip = true;

					continue;;
				}
				
				log("If");
				
				bool eval = w.size() > 0 and w[0] != UNDEFINED and w[0]->is_simple_value()
					and w[0]->value != ""
					and w[0]->value != "0"
					;
				
				j++;
		
				if (!eval) {
					j = go_to_close_bracket(j,cd);
					break;
				}
				
				object* lam = new object("");
				lam->fn.a = j;
				lam->fn.function_name = unprefix(cd[j]);
				j = go_to_close_bracket(j,cd);
				lam->fn.b = j;
		
				mutex__action.unlock();
				run_(cd, lam->fn, UNDEFINED, sttr, false, NULL);
				mutex__action.lock();
				delete lam;
							
				} break;
			
			case '=': // "=="
				mode__equal = true;	
				continue;
				
			case ',':
				log("Cumulation");

				
//old
//				acc.insert(acc.end(), w.begin(), w.end());
//				w.clear();

//new
				accS.emplace_back(w);
				w.clear();
				continue;
				
			case ']':
				log("Resume");
				
//old				
//				w.insert(w.begin(), acc.begin(), acc.end());
//				acc.clear();
	
//new							
				continue;
			
			case GOTOCHAR:
				break;
//			case '[': { // instance operator []
//				object* instance = new object("");
//				string proinstance = "root.foo";
//				for (auto it = o.lower_bound(proinstance); it != o.end(); ++it) {
//					if (!stw(it->first, proinstance)) {
//						break;
//					}
//
//					cout<<"-- "<<it->first;
//				}
//				break;
//			}
			case '\\':
				break;
			case '&':
			case '#':
				if (i == STATIC_TOKEN) {
					log("skipping #static / &");
					while (cd[j] != "#staticend") j++;
				}
				break;
			case '<': {
				if (i == "<>") {
					w.emplace_back(new object(""));
					continue;	
				}
				
				log("S Cumulation");
				accS.emplace_back(w);
				w.clear();
				} continue;
			case '>': { // ">>"
			
				if (i == ">") {
					log("S Resume");
					object* cluster = cd[j-1][0] != '@' ? new object(w) : w.back(); // stessa cosa del ${ } !!!!! fix TBA [*]
					accS.back().push_back(cluster);
					w = accS.back();
					accS.pop_back();
					continue;	
				}
			
				bool constdeclaration = false;
				if (w.size() > 1) w = {new object(w)};
			
				string action = i;
				vector<string> target;
				j++;
				//target is a vector to manage also nested objects (x.a.b --> x .a .b : the name is splitted in slugs)
				string radix = cd[j];
				
				if (cd[j/*+1*/][0] == '{') {
					log("case of first and already ${ }");	
					int a = j+1;
					int b = go_to_close_bracket(a,cd);
								
					log("Lambda sub: " + to_string(a) + " : " + to_string(b)); 
						
					functor br;
					br.a = a;
					br.b = b;
					br.function_name = unprefix(cd[j+1]);
					
					emp(params);
					if (it != NULL) emp(it);
					object* stringedsubkey = run_(cd, br, params, sttr, false, it).returning;
					radix = "$" + stringedsubkey->str(); // spaces are no problem since it's a token managed here
					
					damp(stringedsubkey);
				}
				
				if (radix[0] == '*') {
					flog("Inline declaration found: ");
					radix = unprefix(radix);
					// inline declaration detected
					string variable_name = unprefix(cd[j]) + (!pre
						? ("." + thread_tag())
						: (string)"");
					auto x = put_obj(variable_name, (string)"");
					if (j+1 < cd.size() and cd[j+1] == "#const") {
						constdeclaration = true;
						log("Const declaration of " + radix + " detected");
					}
					
					if (pre) { //in pre case no worry of async
						o[variable_name].isstatic = true;
					}
					log_objects();
				}
				
				target.push_back(radix);
				while (j+1<cd.size() and cd[j+1][0] == '.') {
					if (cd[j+2][0] == '{') { // in case of >> x .${ } 
						int a = j+2;
						int b = go_to_close_bracket(a,cd);
						log("Lambda sub: " + to_string(a) + " : " + to_string(b)); 
						
						functor br;
						br.a = a;
						br.b = b;
						br.function_name = unprefix(cd[j+2]);
						
						emp(params);
						if (it != NULL) emp(it);
						object* stringedsubkey = run_(cd, br, params, sttr, false, it).returning;
						string stringedkey = stringedsubkey->str();
						target.push_back("." + stringedkey);
						
						j = b;
						damp(stringedsubkey);
					}					
					else {
						target.push_back(cd[j+1]);
						j++;
					}
				}
				log("TARGET STACK: " + vector_to_string(target,true));
				
				if (w.empty()) {
					flog("Nothing to flush");
					w = { UNDEFINED };
				}

				if (w.size() > 1) { //only the last element is considered part of the flush instruction
					for (int l=0; l+1<w.size(); l++) damp(w[l]);
					w = {w.back()};
				}
				
				object* from = w[0];
				flog("FROM: " + from->str());
				
				/* CRITIC PART */
//				bool undefinedradix = false;
				auto find_to = [&]() {
				
							object* filler;
						
							object*& rradix = target[0][0] == '$'
								? getReference(unprefix(target[0]), sttr, params, it, filler, true, true, w)
								: tfind_obj(target[0], sttr, true);
					
					if (rradix == UNDEFINED) {
						log("Undefined radix detected: aborting flush");
						return make_pair(ref(rradix), -1); //(see [*101])
					}
					
					if (rradix->isconst) {
						return make_pair(ref(rradix), -2); //(see [*202])
					}
						
					
							if (target.size() == 1) {
		//						cout<<"Case target length = 1\n";
								return make_pair(ref(rradix), 1);
							}
							
							object* radix = rradix; //reference is caneled since object* (and not object*&)
							object* middle = radix;
							for (int l=1; l+1<target.size(); l++) //until the penultimate token
								middle = getSub(middle, unprefix(target[l]), true).first; //reference is caneled since object* (and not object*&)
							
							int parent_owners = middle->owners;
							object*& r = getSub(middle, unprefix(target.back()), true).first;
							
							return make_pair(ref(r), parent_owners);
				};
				
				auto tobox = find_to();
				object*& to = tobox.first;
				
				if (tobox.second == -1) {
					break; //flush to undefined case (see [*101])
				}
				
				if (tobox.second == -2) {
					break; //flush to undefined case (see [*202])
				}
//				cout<<"TO: "<<to->str()<<endl;
//				cout<<"FROM: "<<from->str()<<endl;
				
				// pre consts implementation
						// after const implementations
						bool fromconst = from->isconst;
				string futurename = to->name;
//				cout<<"Flush in-owners: "<<tobox.second<<endl;
				for (int l=0; l<tobox.second; l++) damp(to);
						if (!constdeclaration //managing inline const declarations
						and !fromconst) //managing flush from const to an object
				to = from; //managing non const inline declarations
						else {
	//						cout<<"Flush to const\n";
							object* clone = from->clone();
							to = clone;
							if (constdeclaration) markAsConst(clone);
						}
				to->name = futurename; //same as from->name = futurename, but used to so you no need to use also future_clone
				for (int l=0; l<tobox.second; l++) emp(to);
						if (constdeclaration or fromconst) damp(to); // don't know why but seems right 
								
				/* END OF CRITIC PART */
				
				END_OF_FLUSH:
//				flog("TO_AFTER: " + to->str() + " [" + streamstring(to) + "]");
				log_objects();
				
				/* added 16.08.2024 */
				polish = true;
				pol();
				/* */
				
				} break;
			
				/* a const object passed preserve its constness even if the reference name has changed
					x --> $0 
					
					a const object flushed into another object looses its constness in the new object
					
					in a inline declaration the const imposition does not effect the "from" objects
					
					a const object cannot be changed in any way, neither its properties
					
					to get a clone of a const object but with no constness use the ->clone method */
					
					
					
			case '{': {
				object* lam = new object("");
				lam->fn.a = j;
				j = go_to_close_bracket(j,cd);
				lam->fn.b = j;
				lam->fn.function_name = unprefix(i);
				pol();
				w.emplace_back(lam);
				} continue;
			
//			case '&': { //similar to SETTER but accept only objects and does not accept direct call
//				object* refer = tfind_obj(unprefix(i));
//				emp(refer);
//				
//				pol();
//
//				w.emplace_back(refer);
//				flog("Setted REFERENCER object: '" + refer->str() + "'");
//				
//				} continue;				
			
			default:
				if (i == "++") {
					log("Increment");
					if (!is_number(w[0]->str())) {
						w = { UNDEFINED };
					}
					else {
						w = { new object("ok") };	
					}
					break;
				}
				if (i == "--") {
				
					continue;	
				}
				
				
				if (i.back() == ':') { //skip method implementation
					string func = i.substr(0,i.size()-1);
					flog("Skipping '"+func+"' implementation");
					while (cd[j] != ":"+func) {
						j++;
					}
					log("Left on " + to_string(j) + " : " + cd[j]);
						polish = true; //new
						pol(); //new
					break;
				}

SETTER:			
				if (mode__skip) {
					// no need to damp since it's always an undefined (see ?? operator)
					mode__skip = false;
					continue;
				}
				if (mode__fallback) {
					mode__fallback = false;
					w.pop_back();
				}
				
				string content = i;
				object* refer = NULL;
//				bool direct_function_call = false; /* see [DIRECT] */

				if (is_quoted(content)) content = unquote(i);
				else if (!is_number(i)) {
					refer = tfind_obj(i, sttr);
					
					// direct execution of function : new implementation since velid 0.10.0, removed from 0.11 // [DIRECT]
//					if (refer->is_function() and cd[j+1][0] != '.') {
//						log("Direct call of function");
//						
//						mutex__action.unlock();
//						vector<object*> r = refer->fn.a == -2 // flag to discern native functions
//							? vector<object*>{ invoke_native_method(i, UNDEFINED, j,	cd, sttr, pre) }
//							: vector<object*>{ run(cd, refer->fn, UNDEFINED, 0, sttr, pre).returning };
//						mutex__action.lock();
//
//						refer = r[0];
//						direct_function_call = true;
//					}
//					
//					if (!direct_function_call)
						emp(refer); //the object must be empowered since it's used as subject
					//otherwise the emp will be managed by the run itslelf (perhaps ?!)
					
						/* SPECIAL CASES (MODEs) */					
//						pipedestructurer.push_back(content);
//						cout<<"Pending destructurer: "<<vector_to_string(pipedestructurer, true)<<endl;
						
//						if (mode__destructuring) { // and implicity mode__destructuring == false
//							for (auto& l : pipedestructurer) flush({content}, {l});
//							pipedestructurer.clear();
//						}
				}
				
				pol();
				
				object* toemplace = refer != NULL ? refer : new object(content);
				w.emplace_back(toemplace);
				
					if (mode__equal) {
						string m__a = w[0]->str();
						string m__b = w[1]->str();
						polish = true;
						pol();
//						cout<<"---------->"<<m__a<<" : "<<m__b<<endl;
						w = { new object(m__a == m__b ? "1" : "0") };
						mode__equal = false;
						continue;	
					}	
				
				flog("Setted object: '" + toemplace->str() + "'");
				
//				if (direct_function_call) break; // see [DIRECT] above
				continue;
		}
		polish = true;
	}
#ifdef DEVELOPER
	if (DEBUG) cout<<endl;
#endif
	
RESUME:
	// clear environment objects
	damp_set(bor.function_name, thread_tag());
	
	//damping passed params
	flog("Damping passed params...");
	
	damp(params);
	
	if (re.exitcode == EXIT__STANDARD) {
		re.returning = w[0]; // N.B.: the final cursor of a function execution will always be of length 1 since the -return packaging 
		//^^ N.B.: w is not damped since later will be emp in the caller
	}
	
	log("Returning of '" + bor.function_name + "': " + object_vector_to_string(w) + " [exitcode = " + to_string(re.exitcode) + "]");
	
	if (threadid != -1) {
				
		target->second.counter--;
//		cout<<"COUNTER DOWN at "<<target->second.counter<<" : "<<this_thread::get_id()<<endl;
		if (target->second.counter == 0) {
//			cout<<("Removing thread #" + to_string(threadid))<<endl;
//			cout<<"LOCKB"<<endl;
			mutex__thread.lock();
			threadspool.erase(threadid);
			mutex__thread.unlock();
//			cout<<"UNLOCKB"<<endl;

			log("Polishing thread cursor (exceptionally for threads)");
			polish = true;
			pol();
		}
	}
	
	return re;	
}


/* call run as function or in therad */
run_exit run (vector<string>& cd, functor bor, object* params, int threaded,
				stacktrace sttr,
				bool pre
) {
	// empowers params passed to the function (the param will have then one more owner)
	// it's done here otherwise the caller function could delete the objects before even are passed to the thread
	flog("Empowering params to pass...");
	emp(params);
	
//	if (params.size() > 0) cout<<"]]]"<<params[0]<<endl;
	
	env e;
	e.function_name = bor.function_name;
	e.type = threaded == 0 ? "function" : "thread";	
	e.thread_id = streamstring(std::this_thread::get_id());
	e.a = bor.a;
	e.b = bor.b;
	sttr.push_back(e);
	
	if (threaded == 0)
		return run_(cd, bor, params, sttr, pre, NULL); // last is iterator
	else {
		
		log_objects();
				
		log("Spawning thread...");
//		cout<<"LOCKC"<<endl;
		mutex__thread.lock();
		int new_thread_id = threadspool.size() + 2;
		
		Iterator* nullobject = NULL; //NULL cannot be passed as param in threads
		
		threadbox tb;
		tb.state = THREAD_STATE__ACTIVE;
		tb.threadptr = new thread(run_, 
			ref(cd), bor, params, sttr, false, nullobject); //thread never can be static (aka always pre = false)
		threadspool[new_thread_id] = tb;
		mutex__thread.unlock();
//		cout<<"UNLOCKC"<<endl;
		
		object* thread_handler = new object(to_string(new_thread_id));
		log("########## Thread spawned! " + to_string(new_thread_id));
		
		run_exit re;		
		re.returning = thread_handler;
		re.exitcode = EXIT__STANDARD;
		
		return re;
	}
}
