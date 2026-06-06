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

/** Generic functions, used as utils only in velid */

void log_threads() {
#ifdef DEVELOPER
	if (!DEBUG) return;
	lock_guard<recursive_mutex> lg(mutex__thread);
	if (threadspool.size() == 0) {
		log("THREADS none");
		return;
	}
	log("**************");
	for (auto& l : threadspool) {
		log("THREAD - id " + to_string(l.first) + ", state: " + to_string(l.second.state) + " (native id = " + streamstring(l.second.threadptr->get_id()) + ")");	
	}
	log("**************");
#endif	
}

int getCurrentThreadId() {
//	cout<<"LOCKD"<<endl;
	lock_guard<recursive_mutex> lg(mutex__thread);
	for (auto& k : threadspool) {
//		if (k.second.threadptr == NULL) ralert("fin");
		string native_id = streamstring((k.second.threadptr)->get_id());
		if (native_id != streamstring(this_thread::get_id())) continue;
//		cout<<"UNLOCKD"<<endl;
		return k.first;
	}
//	cout<<"UNLOCKD"<<endl;
	return -1;
}

string thread_tag() {
	return THREAD_TAG_MARKER + streamstring(std::this_thread::get_id());
}

string fix_uri (string s) {
	if (!enw(s,".vld")) return s+".vld";
	return s;
}

void log_libs() {
	vector<string> libs;
	for (auto&& i = reg__libraries.begin(); i != reg__libraries.end(); ++i) 
		libs.push_back(i->first);
	log("LIBS: " + vector_to_string(libs,true));
}

long uuid_counter = 0;
mutex mutex__uuid;
string uuid() {
	string r;
	mutex__uuid.lock();
	r = to_string(uuid_counter);
	uuid_counter++;
	mutex__uuid.unlock();
	return r;
}

string object_vector_to_string(vector<object*> v) {
	vector<string> vv;
	for (auto i : v) vv.push_back(i->str());
	return vector_to_string(vv,true);
}

void heapput (map<object*, object*, compare>& heap, string k, string v) {
	heap[new object(k)] = new object(v);	
}

/* return current function name */
string localize (int p, vector<string>& tokens, bool cumulative) {
	vector<string> locus;
	int i = p;
	int fn = 0;
	while (i >= 0) {
		if (tokens[i][0] == ':') fn++;
		if (tokens[i].back() == ':') fn--;
			
		if (tokens[i].back() == ':' and fn <= 0) {
			return tokens[i];	
		}
		i--;	
	}
	return "";
}

int go_to_close_bracket(int/*&*/ p, vector<string>& tokens) {
	int br = 0;
	do {
		if (tokens[p][0] == '{') br++; //yes, it's right with '{' instead of "{" (due to compatibility in run use)
		if (tokens[p] == "}") br--;
		
		if (br == 0) return p;
		
		p++;
	} while (p < tokens.size());
	return tokens.size() - 1;
}

vector<object*> getEntries (map<object*, object*, compare>& m, bool gc) {
	vector<object*> entries;
	for (auto& i : m) {
		object* e = new object("");
		e->sub[new object("key")] = i.first;
		e->sub[new object("value")] = i.second;
		entries.emplace_back(e);
		if (gc) i.first->owners++;
		if (gc) i.second->owners++;
	}
	return entries;
}

vector<object*> getKeys (object* x, bool gc) {
	vector<object*> keys;
	for (auto& i : x->sub) {
		cout<<"akdhakjsdhkjh\n";
		keys.emplace_back(i.first);
		if (gc) i.first->owners++;
	}
	return keys;
}

vector<object*> getValues (object* x, bool gc) {
	vector<object*> values;
	for (auto& i : x->sub) {
		values.emplace_back(i.second);
		if (gc) i.second->owners++;
	}
	return values;
}

vector<object*> charVector (string m, bool gc) {
	vector<object*> entries;
	for (int i=0; i<m.size(); i++) {
		entries.emplace_back(new object(string(1,m[i])));
	}
	return entries;
}

// Iterator velid wrapper

//int indexOf (vector<object*>& v, object* o) {
//	if (v.empty()) {
//		return -1;
//	}
//	return (o - v[0]) / sizeof(object*);
//}

struct Iterator {
	object* it = NULL;
	int index = -1;
	vector<object*> whole;
		
	Iterator (object* x, int indx, vector<object*> v) {
		it = x;
		index = indx;
		whole = v;	
	}
	
	print() {
#ifdef DEVELOPER
		cout<<"Iterator\n";
		cout<<"IT: "<<(it == NULL ? "NULL" : it->str())<<endl;
		cout<<"INDEX: "<<index<<endl;
		for (auto& i : whole) cout<<(i == NULL ? "NULL" : i->str())<<" ";
		cout<<endl;
#endif	
	}
};

int emp (Iterator* it) {
	for (auto& i : it->whole) emp(i);
	return emp(it->it);
}

int damp (Iterator* it) {
	for (auto& i : it->whole) damp(i);
	return damp(it->it);
}



	
