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

vector<string> alerts;

string localize (int, vector<string>&, bool); //implemented in "general.h"

struct alert_struct {
	string message;
	string type;
	vector<string> tokens;
	int p;
	bool cumulative = false; // ??
	
	string get() {
		string s = "- " + message + "\n";;
				
		string relative = localize(p,tokens, false);	
		
		int chars = 0;
		
		if (p != -1) {
			s += "  Snippet:   ";
			for (int i=p-5; i<=p+5; i++) {
				if (i < 0) continue;
				if (i >= tokens.size()) continue;
	//			cout<<(i == p ? "[" : "")<<tokens[i]<<(i == p ? "]" : "")<<" ";
				s += tokens[i] + " ";
				if (i < p) chars += tokens[i].size() + 1;
			}
			s += "\n";
			for (int i=0; i<chars; i++) s+=" ";
			s += "             ^        ";
			s += "\n";
			
			
		s += "  At: " + unpostfix(relative) + "\n";
		}
		return s;
	}	
};

void push_alert (vector<alert_struct>& alert_vector, string message, 
					vector<string> tokens, int position, bool cumulative) {
	log(message);
	alert_struct as;
	as.message = message;
	as.type = "compilation";
	as.tokens = tokens;
	as.p = position;
	as.cumulative = cumulative;
	alert_vector.push_back(as);
}

void push_alert (vector<alert_struct>& alert_vector, string message, 
					vector<string> tokens, int position) {
	push_alert(alert_vector, message, tokens, position, false);
}

bool ralert (string message) {
 	std::thread::id this_id = std::this_thread::get_id();
	cout<<"ALERT [" + streamstring(this_id)+"] [Runtime] "+message<<endl;
	exit(1);
	return false;
}
