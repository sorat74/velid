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

vector<string> native_functions = {
	"echoln", "echo", "echolln",
//	"oecholn", "oecho", "oecholln",
	
	"vector", "pack", "toMap", "delete",
	
	//"range", "srange", "for", "loop", "while", "dowhile", "map",
	//"read",
	
	"string.concat", "string.popped", "string.reverse",
	
	"tostring", //"chars",
	"vson.stringify",
	
	"eq", "type", "isconst", "clone", //"size", 
	"not", 
	
	//"&",
	"owners", "address",
	
	"import", "launch",
	"await", "sleep", "stop",
	//"readfile", "writefile",
			
	"return", "run", "superreturn", 
	
	"push", "pop",
	
	"for", "map",
	"while", 
	
	"goto", "exit", "break", "continue",
	
	//"++", "--", 
	//"sum", "prod", "div", "lt", "gt", 
	//"math.square", "random",		
	
	//"number", "natural", "digit", "type", "null",	
	
	//"keys", "values", "pairs",
	
	//"sleep", "stop", "exec", "join", 
	"pause",
	
	"sum", "math.sum", "math.square",

#ifdef DEVELOPER
	"damp", "emp",
#endif
};

//vector<string> BASIC_REFERENTIAL_FUNCTIONS = 
//	{"push","import"};
//
//vector<string> BASIC_AUTOPACK_FUNCTIONS = 
//	{"echoln","echo","echolln","secho","secholn","secholln","pecho","pecholn","pecholln","type"};

bool is_native_function (string s) {
	if (contains(native_functions, s)) return true;
	return false;	
} 

vector<string> OPERATORS = {
	"for", "map", "range"
};

vector<string> KEYWORDS = {
	">>", //flush
	//">>>" //flush by reference (unused)
	"{", "}", //lambda function delimiters
	",", "]", //add new section to cursor, resume cursor
	"?", "?^",// if, else-if
	"??", // fallback operator
	"++", "--", //increment, decrement
	"...", //spread operator
	"==", //is equal?
	"[]", //instance operator
	"&", // static section initializer
	"<", ">"
	"<>", //new empty object (contraction of < >)
};

//const char GOTOCHAR = '[';
const char GOTOCHAR = '[';
//const string STATIC_TOKEN = "#static"; // before 0.11
const string STATIC_TOKEN = "&"; // in & after 0.11
const char REFCHAR = '^';

const char THREADCHAR = '~';

bool isKeyChar(char c) {
	if (false
	or c == '.'
	or c == ':'
	or c == '*'
	or c == '\''
	or c == '"'
	or c == '`'
	or c == '%'
	or c == '&'
	or c == '$'
	or c == '?'
// REFCHAR is a key char but should not reported hear beacuse it's exceptionally a reference behavior token starter 
	// thus it's reference should be conpiled like a normale name reference
//	or c == '§' //already removed from parser
	) return true;
	return false;	
}

bool isKeyword (string s) {
	return contains(KEYWORDS,s);
}

bool isRightContexter(string ss) {
	
	vector<string> t = splitbypoint(ss);
	string s = t[0];
	
	if (false
	or s == "%this"
	or s == "%here"
	or s == "%par"
	or s == "%i"
	or s == "%it"
	or s == "%index"
	or s == "%whole"
	) return true;
	return false;
}
