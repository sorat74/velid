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

using namespace std;

recursive_mutex mutex__reg;
map<void*,int> reg__objects;

void reg(void* obj) {
	mutex__reg.lock();
	reg__objects[obj] = 1;
	mutex__reg.unlock();
}

void* getUNDEFINEDref();

struct functor {
	int a = -1; //-1 not enabled, -2 native function, >= 0 synthetic function
	int b = -1; // a == b and a != -2 --> label
	string function_name = "";
};

struct object;
string TYPE__LAMBDA = "Lambda function";

class compare {
	public:
	bool operator()(object*, object*) const;
};

bool numericProps(object* p, bool cardinal_required);

struct object {
#ifdef DEVELOPER
	bool dev__silent = false;
#endif
	bool native = false;
//	bool isrefernce = false;
	bool isconst = false;
	string name = "";
	
	string value = "";
	map<object*, object*,compare> sub;

//	vector<object*> bar;
		string type = "";
			
	functor fn;
	
	bool delete_reservation = false;
	recursive_mutex mutex__own;
	
	long owners = 1; //count all the place where the object is accessible from
	
	object (string val) {
		value = val;
		slog("Created object: '" + val + "' [" + streamstring(this) +"]");
		reg(this);
	}
	
	//this method lighten the debug output
	object (string val, string NOREG) {
		value = val;
#ifdef DEVELOPER
		dev__silent = true;
#endif
	}
	
	object (vector<object*> v) {
//		bar = v;
		for (int i=0; i<v.size(); i++) {
			sub[new object(to_string(i))] = v[i];	
		}

		slog("Created object (from vector): '" + str() + "' [" + streamstring(this) +"]");
		reg(this);
	}
		
	~object() {
#ifdef DEVELOPER
		if (dev__silent) return;
#endif
		reg__objects.erase(this);
		slog("Deleted " + streamstring(this));
	}
	
//	int reset() {
//		value = "";
//		sub.clear();
//		bar.clear();
//		functor nub;
//		fn = nub;
//		native = false;
//	}
	
	bool is_simple_value() {
		return 
			this != (object*)getUNDEFINEDref() 
			and sub.empty() 
//			and bar.empty()
			and fn.a < 0 && fn.b < 0;
	}
	
	bool is_function() {
		return 
		(fn.a != -1 and fn.b != -1 && fn.a != fn.b) // N = N --> label
		or (fn.a == -2 and fn.b == -2) //native function (since they do not have range)
		;	
	}
	
	string str() {
		return str(1,vector<object*>{},"");
	}
	
	string str (int n, vector<object*> chain, string mode) {
						
		if (fn.a != -1) {
			
			string fn_type = "Function";
			if (fn.a == fn.b and fn.a != -2) fn_type = "Label";
			if (stw(fn.function_name, "$")) fn_type = TYPE__LAMBDA;
			
			return "[ " + fn_type
#ifdef DEVELOPER			
			+ (DEBUG ? (" " + to_string(fn.a) + ":" + to_string(fn.b)) : "") 
#endif			
			+ (fn_type != TYPE__LAMBDA 
				? (" " + fn.function_name) 
				: ""
			)
			+ " ]";
		}


		int circular = index_of(chain,this);
		if (circular != -1) return "[Circular " + to_string(chain.size()-circular)+"]";
		
		
				
		if (this == getUNDEFINEDref()) {
			return "undefined";	
		}
		
		if (is_simple_value()) {
			return value; // last leaf case
		}
		
		chain.push_back(this);
		
		string s = "<";
		
//		if (!bar.empty()) {
//			for (auto& i : bar) {	
//				// log("O------"+	i->str(0,chain,NS));
//#ifdef DEVELOPER				
//				if (DEBUG) 
//				s 	+= streamstring(i) + "{" + to_string(i->owners) + "} -> ";
//#endif
//				bool temp__is_i_number = is_number(i->str());
//				s	+= " " + ((i->is_simple_value())
//						? (	(temp__is_i_number ? "" : "'")	 + i->str(0,chain,"") + (temp__is_i_number ? "" : "'")	)
//						: i->str(n+1,chain,"")
//					);
//					
//				if (DEBUG)
//				s   += " ";
//			}
//			s += " >";
//			return s;
//		}


		if (numericProps(this, true))  {
			for (auto& ii : sub) {
				auto i = ii.second;
				// log("O------"+	i->str(0,chain,NS));
#ifdef DEVELOPER				
				if (DEBUG) 
				s 	+= streamstring(i) + "{" + to_string(i->owners) + "} -> ";
#endif
				bool temp__is_i_number = is_number(i->str());
				s	+= " " + ((i->is_simple_value())
						? (	(temp__is_i_number ? "" : "'")	 + i->str(0,chain,"") + (temp__is_i_number ? "" : "'")	)
						: i->str(n+1,chain,"")
					);
					
				if (DEBUG)
				s   += " ";
			}
			s += " >";
			return s;
		}
		
		for (auto i : sub) {

			s 	+= "\n" + nTAB(n);

#ifdef DEVELOPER
			if (DEBUG) 
			s 	+= streamstring(i.second) + "{" + to_string(i.second->owners) + "} -> ";
#endif

			s	+= ((i.second->is_simple_value())
					? is_number(i.second->str(0,chain,""))
						? i.second->str(0,chain,"")
						: ("'" + i.second->str(0,chain,"") + "'")
					: i.second->str(n+1,chain,"")
				);

			s 	+= " @";

#ifdef DEVELOPER
			if (DEBUG)
			s 	+= " " + streamstring(i.first) + "{" + to_string(i.first->owners) + "} -> ";
#endif

			s	+= (
				i.first->is_simple_value()
					? ((has_spaces(i.first->value) or i.first->value == "")
						? ("'" + i.first->value + "'")
						: i.first->value)
					: (mode == "reduced" ? "[Object]" : i.first->str(n+1,chain,""))
				);
		}
		s += "\n" + nTAB(n-1) + ">";
	
		return s;
	}
	
	object* clone() { //deep copy
		object* copy = new object(value);
		
		for (auto& i : sub) 
			copy->sub[i.first->clone()] = i.second->clone();	
//		for (auto& i : bar) 
//			copy->bar.emplace_back(i->clone());
		copy->fn = fn;
		
		copy->name = name;
		
		return copy;
	}
};

//object* toMap (object* x) {
//	object* y = new object("");
////	for (int i=0; i<x->bar.size(); i++) {
//		object* nukey = new object(to_string(i));
////		nukey->owners = x->owners; // copy owners is required????
//		y->sub[nukey] = x->bar[i];	
//	}
//	return y;
//}

bool compare::operator()(object* x, object* y) const
	{ return (x->str() < y->str()); }

object* UNDEFINED;
void* getUNDEFINEDref() {
	return UNDEFINED;
}
vector<object*> NULLO;
// heap
struct pile {
	vector<object*> stack; //stack needed for recursive functions calls
	int thread_using_counter = 0; //fix // counter of how many thread the object is use in (needed for gc)
	bool isstatic = false;
};

recursive_mutex mutex__heap;
map<string, pile> o;

object* put_obj (string name, object* obj) {
	lock_guard<recursive_mutex> lg(mutex__heap);
	
		obj->name = name; //new
	
	o[name].stack.emplace_back(obj);
	return o[name].stack.back();
}

object* put_obj (string name, string content) {
	return put_obj(name, new object(content));
}

void log_objects() {
#ifdef DEVELOPER
	if (!DEBUG) return;
	lock_guard<recursive_mutex> lg(mutex__heap);
	
	if (o.empty()) {
		log("OBJECTS: none"); 
		return;
	}
	
	log("---------------------");
	
	log("OBJECTS:");
	for (auto&& it : o) {
		for (auto l : it.second.stack) {

			if (l->dev__silent) continue;

			log(
				+ "THR = " + to_string(it.second.thread_using_counter)
				+ "\tName: " + padRight(it.first, 9)
				+ "\t[" + streamstring(l) + "]"
				+ "\tFn: [" + to_string(l->fn.a) + ":" + to_string(l->fn.b) + "]"
				+ "\tOwn: " + to_string(l->owners) + " "
				+ "\tValue: " + l->str()
			);
		}
	}	
	log("gen = " + to_string(reg__objects.size()));
	log("---------------------");	
#endif
}

void log_reg_objects() {
#ifdef DEVELOPER
	if (reg__objects.size() == 0) return;
	lock_guard<recursive_mutex> lg(mutex__heap);
	wlog("GC Error: left " + to_string(reg__objects.size()) + " elements");
	for (auto&& it : reg__objects) {
		wlog("- " 
			+ ((object*)it.first)->value 
			+ " ["+streamstring(it.first)+"]" 
			+ " {" + to_string(((object*)it.first)->owners) + "}"
//			+ (((object*)it.first)->isstatic ? " (static)" : (string)"")
		);
	}
#endif
}


int damp (object* x, vector<object*> chain) {
	//returns:
	// -1 delayed delete
	// 0 deleted
	// 1 reduced
	// aborted since native object

	lock_guard<recursive_mutex> lg(x->mutex__own);
	
	if (x->native) {
		slog("Damp aborted: native object");
		return 2;
	}
//	if (x->isstatic) {
//		slog("Damp aborted: static object");
//		return 4;
//	}
	
	if (x->owners == 0) ralert("Memory error: " + streamstring(x) + 
		(LENS ? (" " + x->str()) : "")
	); //moved up of 1 line to prevent unsafe behavior
	x->owners--;
//	if (x->owners < 0) ralert("Memory error: " + streamstring(x)); //moved up of 1 line to prevent unsafe behavior

	slog("Damped "+streamstring(x)+" from "+to_string(x->owners+1)+" to "+to_string(x->owners));
	
	/* the delete operation cannot be done here, since the children have to be scanned yet.
	   Thus a delete reservation is set. To recognize the reservation is local to a function call
	   another variable here_reservation is set true.
	   DELETE RESERVATION		HERE DELETE		DELETE OBJECT?
	   Yes						Yes				Yes
	   Yes						No				No
	   No						Yes				NOT POSSIBLE
	   No						No				No (just reduction)
	*/
	bool here_reservation = false;
	if (x->owners == 0) {
		x->delete_reservation = true;
		here_reservation = true;
	}
	
	
	if (contains(chain,x)) goto EXIT;
	chain.push_back(x);
	
	//damping all child objects	
	for (auto& i : x->sub) {
		damp(i.first, chain);
		damp(i.second, chain);
	}
//	for (auto& a : x->bar) damp(a,chain);
	
	EXIT:
	if (x->owners == 0) {
		
		if (!here_reservation and x->delete_reservation) return -1; 
		
		delete x;
		return 0;
		
	}
	else 
	slog("§ Reduced [ " + streamstring(x) + " : " + monoline(x->str()) + " : {" + to_string(x->owners)+ "} ]");
	return 1;
}

int damp (object* x) {
	return damp(x, NULLO);
}

int emp (object* x, vector<object*> chain) {

	lock_guard<recursive_mutex> lg(x->mutex__own);
	
	if (x->native) {
		slog("Emp aborted: native object");
		return 2;
	}
//	if (x->isstatic) {
//		slog("Emp aborted: static object");
//		return 4;
//	}

	x->owners++;
	
	slog("§ Empowered [ " + streamstring(x) + " : " + monoline(x->str()) + " : {" + to_string(x->owners)+ "} ]");
	if (contains(chain,x)) return -1;
	
	chain.push_back(x);
	
	//empowering child objects
	for (auto& i : x->sub) {		
		emp(i.first, chain);
		emp(i.second, chain);
	}
//	for (auto& a : x->bar) emp(a,chain);
	return 0;
}

int emp (object* x) {
	return emp(x,NULLO);
}


void damp_set (string key, string suffix) {
	lock_guard<recursive_mutex> lg(mutex__heap);
	log("DAMP SET");
	log("Damping set with key '"+key+"' & suffix: "+suffix);
	
	auto itlow = o.upper_bound(key); //it's more correct actually upper_bound since only the content of an env. 
	
	for (auto it = itlow; it != o.end(); ) {
		
////		slog("---- " + it->first);
		
		if (!stw(it->first, key)) break;
		if (!enw(it->first, suffix)) {
			++it;
			continue;
		}
		
		if (it->second.thread_using_counter > 0) {
			++it;
			continue;
		}
		
		flog("- " + it->first + " {" + to_string(it->second.stack.back()->owners) + "}" );
		
		damp(it->second.stack.back());
		
		if (it->second.stack.size() == 1) {
			log("Heap erase at: " + it->first);
			it = o.erase(it);
		}
		else {
			log("Heap stack pop at: " + it->first);
			it->second.stack.pop_back();
			++it;
			continue;
		}
	}
	
	log("END OF DAMP");
}

/* return <reference, found/notfound> */
pair<object*&, bool> find_obj (string name) { 
	lock_guard<recursive_mutex> lg(mutex__heap);
	auto p = o.find(name);
	if (p == o.end()) {
		return make_pair(ref(UNDEFINED), false);
	}

	object*& r = o.at(name).stack.back();
	return make_pair(ref(r), true);
}

void markAsConst(object* x) {
	x->isconst = true;
//	for (auto& i : x->bar) markAsConst(i);
	for (auto& l : x->sub) {
		markAsConst(l.first);
		markAsConst(l.second);
	}
}
//object*& gen() {
//	mutex__reg.lock();
//	if (reg__objects.empty()) {
//		object* nuobject = new object("");
//		return nuobject;
//	}
//	
//	mutex__reg.lock();
//}

object* pack (vector<object*> v) {
	object* p = new object("");
	for (int i=0; i<v.size(); i++) {
		object* key = new object(to_string(i));
		p->sub[key] = v[i];
	}
	return p;
}

object* pack (object* x) {
	object* key = new object("0");
	object* p = new object("");
	p->sub[key] = x;
	return p;	
}

//vector<object*> depack (object* p) {
//	vector<object*> v
//		= p->bar;
//	;
////	cout<<"------------->>>>>\n";
////	cout<<p->str()<<endl;
//	for (int i=0; i<p->sub.size(); i++) {
//		object* tkey = new object(to_string(i));
//		if (p->sub.find(tkey) == p->sub.end()) ralert("Not implemented yet [object's sub not canonical indexing]");
//		v.emplace_back(p->sub[tkey]);
//		delete tkey;
//	}
//	return v;
//}

bool numericProps(object* p, bool cardinal_required) {
	int index = 0;
	for (auto& i : p->sub) {
		string thekey = i.first->str();
		if (!is_number(thekey)) return false;
		if (cardinal_required) {
			if (stod(thekey) == index) {}
			else return false;
		}
		index++;
	}
	return true;
}
