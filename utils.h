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

string unprefix (string item) {
	return item.substr(1,item.size()-1);
}

string unpostfix (string item) {
	return item.substr(0,item.size()-1);
}


string unquote (string item) {
	return item.substr(1,item.size()-2);
}

bool is_quoted (string item) {
	return item.size() >= 2 and (item[0] == '"' or item[0] == '\'' or item[0] == '`') and item[0] == item.back();
}

string quote (string item) {
	return "'" + item + "'";
}

string vector_to_string (vector<string> v, bool delimit) {
	string s = "";
	if (delimit) for (auto i : v) s += '[' + i + ']';
	else for (auto i : v) s += i + " ";
	return s;
}

string vector_to_text (vector<string> v) {
	string s = "";
	for (auto i : v) 
		s += i + "\n";
	if (s.size() > 0) s.pop_back();
	return s;
}

template <typename T>
vector<T> array_to_vector (T x[]) {
	return vector<T>(x, x + sizeof x / sizeof x[0]);
}

/* end with */
bool enw (string word, string suffix) {
	if (word.size() < suffix.size()) return false;
	if (word.substr(word.size()-suffix.size(), suffix.size()) == suffix) return true;
	return false;
}

/* start with */
bool stw (string word, string radix) {
	if (word.substr(0,radix.size()) == radix) return true;
	return false;
}

/** replace with b the radix of a string if it's equal to a, else return s 
replace_radix("redapple","red","green") --> greenapple
replace_radix("redapple","blue","green") --> redapple */
string replace_radix (string s, string a, string b) {
	if (stw(s,a)) return s.replace(0,a.size(),b);
	return s;
}

string replace_all (string s, char a, char b) {
	for (auto& i : s) {
		if (i == a) i = b;
	}
	return s;
}

bool has_spaces (string s) {
	bool r = false;
	for (auto i : s) if (i == ' ' or i == '\t' or i == '\n') r = true;
	return r;
}

string pad_spaces_right (string s, int length) {
	string z = s;
	for (int i=0; i<length-(int)s.size(); i++) z += " ";
	return z;
}

bool contains (string s, char c) {
	for (auto i : s) if (i == c) return true;
	return false;	
}

template <typename T>
bool contains (vector<T>& v, T s) {
	for (auto i : v) if (i == s) return true;
	return false;
}

template <typename T>
int index_of (vector<T>& v, T s) {
	for (int i=0; i<v.size(); i++) if (v[i] == s) return i;
	return -1;
}

template <typename T>
vector<T> reversed (T v[]) {
	vector<T> y;
	for (int i=v.size()-1; i>=0; i--)
		y.push_back(v[i]);
	return y;
}

string read_file (string filename) {
	
	string s = "";
	char c;
	
	ifstream In (filename);
	
	if (!In.good()) {
		In.close();
		return s;
	}
	
	while (In.good()){
		In.get(c);
		s += c;
	}
	s.pop_back();
	
	In.close();
	return s;
}

void write_file (string filename, string content, bool append, bool dry) {
	if (dry) {
		cout<<"["<<filename<<"] "<<content<<endl;
		return;	
	}
	ofstream Out (filename, append? fstream::app : fstream::trunc);
	Out<<content;
	Out.close();
}

/* numbers string */
bool is_digit (char i) {
	return (int)i >= 48 and (int)i <= 57;	
}

bool is_natural_number (string item) {
	for (auto& i : item) {
		if (!is_digit(i)) return false;
	}
	return true;
}

bool is_number (string x) {
	int npoints = 0;
	for (auto& i : x) if (i=='.') npoints++;
	if (npoints > 1) return false;
	
	if (x == "") return false;
	if (x[0] != '-' and !isdigit(x[0])) return false;
	
	for (int i=1; i<x.size(); i++) if (isdigit(x[i]) == false and x[i] != '.') return false;	
	return true;
}


int count_char_in_string (string item, char c) {
	int count = 0;
	for (char i : item) if (i == c) count++;
	return count;
}

unsigned int max_value (vector<unsigned int> values) {
	int relative_max = 0;
	for (auto i : values) if (i > relative_max) relative_max = i;
	return relative_max;
}

double abs (double x) {
	return x < 0 ? -x : x;	
}


template <typename T>
vector<T> create_set (vector<T> values) {
	map<T,bool> m;
	for (auto& i : values) m[i] = true;
	vector<T> r;
	for (auto i : m) r.push_back(i.first);
	return r;
}

template <typename T>
bool has_duplicates (vector<T> v) {
	return create_set(v).size() != v.size();
}

vector<string> popped (vector<string> v) {
	v.pop_back();
	return v;
}

vector<string> splitbychar (string s, char c) {
	vector<string> tokens;
	string token = "";
	for (auto i : s) {
		if (i == c) 
		{
			tokens.push_back(token);
			token = "";
			continue;
		}
		token += i;
	}
	tokens.push_back(token);
	return tokens;
}

vector<string> splitbyset (string s, vector<string> se, bool keep) {
	
	// allow reverse order of the keys map (declared later)
	class compare { 
		public:
		bool operator()(string x, string y) const
			{ return x > y; }
	 };
	
	map<string,int,compare> keys;
	for (auto i : se) keys[i] = 0;
	
	vector<string> tokens;
	string token = "";
	
	for (int j=0; j<s.size(); ) {
		
		for (auto key : keys) {
			string k = key.first;
			
			if (j + k.size() <= s.size() and s.substr(j,k.size()) == k) 
			{
				tokens.push_back(token);
				token = "";
				if (keep) {
					tokens.push_back(k);	
				}
				j += k.size();
				goto SKIP;
			}
		}	
		
		token += s[j];
		j++;
		
		
		SKIP: {}
	}
	
	tokens.push_back(token);

	return tokens;
}

vector<string> splitbystring (string s, string c, bool keep) {
		
	vector<string> tokens;
	string token = "";
	
	for (int j=0; j<s.size(); ) {
				
		if (j + c.size() <= s.size() and s.substr(j,c.size()) == c) 
		{
			tokens.push_back(token);
			token = "";
			if (keep) {
				tokens.push_back(c);	
			}
			j += c.size();
		}
		else 
		{
			token += s[j];
			j++;
		}	
		
	}
	
	tokens.push_back(token);

	return tokens;
}

vector<string> splitbypoint (string s) {
	return splitbychar(s,'.');
}


string interpoint (vector<string> items) {
	string s = "";
	for (auto& i : items) s += i + ".";
	if (s != "") s.pop_back();
	return s;
}

string interpoint (vector<string> items, string another_item) {
	items.push_back(another_item);
	return interpoint(items);	
}


template <typename T>
string streamstring(T* x) {
	stringstream ss;
	ss << x;
	return ss.str();
}

template <typename T>
string streamstring(T x) {
	stringstream ss;
	ss << x;
	return ss.str();
}

string poppedinterpoint (vector<string> v) {
	return interpoint(popped(v));	
}

string ninterpoint (vector<string> v, int n) {
	vector<string> vv;
	for (int i=0; i<n; i++) vv.push_back(v[i]);
	
	return interpoint(vv);
}

/* **************************** MORE SPECIAL ****************************** */
const string TAB = "   ";
string nTAB (int n) {
	string s = "";
	for (int i=0; i<n; i++) s += TAB;
	return s;
}

string no_trailing_zero (string s) {
	if (!contains(s,'.')) return s;
	while (s.back() == '0') s.pop_back();
	if (s.back() == '.') s.pop_back();
	return s;	
}

string to_pstring (const double a_value, const int n = 15)
{
    std::ostringstream out;
    out.precision(n);
    out << std::fixed << a_value;
    return no_trailing_zero(out.str());
}

string monoline (string x) {
	string s = "";
	if (x == "") return "<>";
	if (x == "\n") return "<ENDL>";
	if (x == "\t") return "<TAB>";
	for (auto i : x) {
		if (i == '\n') s += " ";
		else if (i == '\t') s += " ";
		else s += i;
	}
	return s;
}

vector<string> remove_empty_tokens (vector<string> v) {
	vector<string> r;
	for (auto i : v) if (i != "") r.push_back(i);
	return r;
}

recursive_mutex uuid_mutex;
int counter = 0;
string getUUID() {
	lock_guard<recursive_mutex> locker(uuid_mutex);
	int int_uuid = counter++;
	if (counter == INT_MAX) counter = 0;
	return to_string(int_uuid);
}

string padLeft (string s, int n) {
	string z = s;
	for (int i=0; i<n - (int)s.size(); i++) 
		z.insert(z.begin(),' ');
	return z;
}

string padRight (string s, int n) {
	string z = s;
	for (int i=0; i<n - (int)s.size(); i++) 
		z.push_back(' ');
	return z;
}

string no_trailing_0 (string str) {
	str.erase ( str.find_last_not_of('0') + 1, std::string::npos );
	str.erase ( str.find_last_not_of('.') + 1, std::string::npos );	
	return str;
}

//string unfold (vector<object*> v) {
//	string s = "";
//	for (auto i : v) s += streamstring(i) + " ";
//	return s;
//}

//int uuidcounter = 0;
//mutex uuidcounter_mutex;
//int getUUID() {
//	uuidcounter_mutex.lock();
//	int r = uuidcounter++;
//	uuidcounter_mutex.unlock();
//	return r;	
//}

//template <typename T1, typename T2>
//vector<T1> get_keys (map<T1,T2>);

//template <typename T1, typename T2>
//vector<T2> get_values (map<T1,T2>);

//template <typename T1, typename T2>
//vector<T1> get_keys (map<T1,T2> M) {
//	vector<T1> r;
//	for (auto i : M) r.push_back(i.first);
//	return r;
//}

//template <typename T1, typename T2>
// vector<T2> get_values (map<T1,T2> M) {
//	vector<T2> r;
//	for (auto i : M) r.push_back(i.second);
//	return r;
//}

// string slice (string item, int na, unsigned int nb) {
//	return item.substr(na,item.size()-nb-na);
//}

//string trim (string item) {
//	while (item.size() > 0 and (
//		item.back() == ' ' or item.back() == '\n' or item.back() == '\t' or item.back() == '\0')) item.pop_back();
//	while (item.size() > 0 and (
//		item[0] == ' ' or item[0] == '\n' or item[0] == '\t' or item[0] == '\0')) item.erase(item.begin());
//	return item;	
//}

