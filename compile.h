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

int compile (vector<string>&, 
				vector<alert_struct>&,
				vector<string>&);

mutex mutex__code;

/** merge new code and compiled markers in the heap */
void merge (vector<string>& tcode) {
	if (code.size() + tcode.size() > CODE_MAX_SIZE) {
		console.warn("Code length exceded, import aborted.");
		exit(3);
	}
		
	for (int j=0; j<tcode.size(); j++) {
		
		auto i = tcode[j];
		
		functor fn;
		
		if (i.back() == ':') {
			log("> Marking opening for "+i + " -> " + to_string(j));
			object* x = new object("");
			x->fn.a = j
				+ code.size() // code may contain already some stuff
			;
			x->fn.function_name = unpostfix(i);
			put_obj(unpostfix(i), x);
			
			log_objects();
		}
		else if (i[0] == ':') {
			log("> Marking closing for "+i + " -> " + to_string(j));
			find_obj(unprefix(i)).first->fn.b = j
				+ code.size() // code may contain already some stuff
			;
			
			log_objects();
		}
		
		
		if (i[0] == GOTOCHAR) {
			log("> Marking " + i);
			object* x = new object("goto");
			x->fn.a = j
				+ code.size() // code may contain already some stuff
			;
			x->fn.b = j
				+ code.size() // code may contain already some stuff
			;
			x->fn.function_name = unprefix(i);
			put_obj(unprefix(i),x);
		}
	}
	
	mutex__code.lock();
	for (auto& i : tcode) {
		code.push_back(i);
	}
	mutex__code.unlock();
}

#include "importer.h"

void final_polish() {
	//fix	
}

void static_run (vector<string>& tokens) {
	
	log("****************** PRE ******************");
	
	vector<pair<int,int>> static_phrases;
	for (int i=0; i<tokens.size(); i++) {
		
		if (tokens[i] != STATIC_TOKEN) continue;
		
		pair<int,int> pr = make_pair(0,0);
		
		pr.first = i;
	
		while (tokens[i] != "#staticend") {
			i++;
		}
		
		pr.second = i;
				
		static_phrases.push_back(pr);
	}
	
	for (auto i : static_phrases) {
		functor bor;
		bor.a = i.first;
		bor.b = i.second;
		bor.function_name = "pre";
		
		spacelog();
		
		log("PRE run " + to_string(bor.a) + " : " + to_string(bor.b));
		run_ (tokens, bor, UNDEFINED, vector<env>{}, (bool)"pre", NULL);
	}
}

/**	boot importet libraries give hard fail, wheter
	runtime imported libraries give message error but
	no stop of velid */
void attach (string file, string alias, bool boot, bool just_compile, bool direct_code_passed) {
	log("ATTACHING " + file + " as " + alias);
	
	vector<string> tcode;
	vector<alert_struct> talerts;
	import_code(
		file,
		alias,
		tcode,
		talerts,
		direct_code_passed
	);
	
	vector<string> cmpcode;
	compile(tcode, talerts, cmpcode);
		
	if (!talerts.empty() and boot) {
		cout<<"N. "<<talerts.size()<<" ALERTS:\n";
		for (auto i : talerts) 
			cout<<i.get()<<endl;
		final_polish();
		exit(1);
	}
	
	if (just_compile) {
		cout<<"Compiled.\n";
		exit(0);	
	}
	
	for (auto& i : talerts) {
		console.warn(i.get());
	}
	
	merge(cmpcode);	
	static_run(cmpcode);
	
	log("END OF ATTACHING file " + file);
}

string get_object_scope (string object_name, vector<string> ll, map<string,int> oo, 
						 map<string,int> spaces, vector<alert_struct>& outalerts) {
	
//	cout<<">>>>>>>>> "<<object_name<<endl;
	
//	for (auto l : spaces)
//		cout<<"-- "<<l.first<<endl;
	
	spaces[""] = 1; //include empty space as possible space too
	vector<string> results;
	for (auto sp = spaces.begin(); sp != spaces.end(); ++sp) {

//		log("GET OBJECT SCOPE: ["+sp->first+"]"+object_name+", LL: "+vector_to_string(ll,true));
	//	for (auto i : oo) cout<<"####### "+i.first<<endl;
		vector<string> locuses = ll;
		string obj_stack;
		
		int ntimes = locuses.size()+1;
			
		for (int i=1; i<=ntimes; i++) {
			obj_stack = interpoint(locuses,sp->first == "" ? object_name : sp->first+"."+object_name);
//			log("-------> "+obj_stack);
			if (oo.find(obj_stack) !=  oo.end()) {
				if (!contains(results,obj_stack)) results.push_back(obj_stack);
				goto NEXT;
			}
			
			if (i != ntimes) locuses.pop_back();	
		}
		
		NEXT: {}
	}
	
	if (results.size() > 1 ) {
		
		/* to optim */
		int max = splitbypoint(results[0]).size();
		int id = 0;
		for (int l=1; l<results.size(); l++) {
			if (splitbypoint(results[l]).size() > max) {
				max = splitbypoint(results[l]).size();
				id = l;
			}
		}
		
		int count = 0;
		for (auto l : results) if (splitbypoint(l).size() == max) count++;
		
		if (count == 1) return results[id];
		/** to optim */
		
		
		push_alert(outalerts,"Conflicts in autospacing "+vector_to_string(results,true),{},-1);
		return results[0];
	}
	if (results.empty()) return "";
	return results[0]; 
}

bool isStringedCanonicalToken (string s) {
	return true;	
}

int compile (vector<string>& tokens, 
				vector<alert_struct>& alerts,
				vector<string>& cmp //compiled code will be here
			) {
			
	log("*************   CHECK   *************");
	for (int j=0; j<tokens.size(); j++) {
		
		auto i = tokens[j];
		
		if (i[0] == '%' and !isRightContexter(i)) {
			push_alert(alerts, "Unrecognized context reference.", tokens, j);
		}
		//fix all errors to list
		if (i[0] == GOTOCHAR and contains(i,'.')) {
			push_alert(alerts, "Goto labels cannot contain points or other reserved characters.", tokens, j);
		}
		if (i[0] == '@' and !is_quoted(unprefix(i)) and contains(i,'.')) {
			push_alert(alerts, "Unquoted prop names cannot contain points or other reserved characters. Use quote or lambda access otherwise.", tokens, j);
		}
		if (i == "@" and (
			(j+1 < tokens.size() and tokens[j+1][0] != '{')
			or 
			(j+1 == tokens.size())
			)) {
			push_alert(alerts, "Prop names cannot be empty.", tokens, j);
		}
		if (i == "*") {
//		if (j > 0 and i == "*" and !isStringedCanonicalToken(tokens[j-1])) {
			push_alert(alerts, "Empty declaration name forbidden.", tokens, j);
		}
		if (i[0] == '*' and contains(i,'.')) {
			push_alert(alerts, "Object names cannot contain points or other reserved characters.", tokens, j);
		}
		if ((i[0] == ':' or i.back() == ':') and contains(i,'.')) {
			push_alert(alerts, "Object names cannot contain points or other reserved characters.", tokens, j);
		}
		if (i == ">>" and (j+1 >= tokens.size() or (isKeyChar(tokens[j+1][0]) and tokens[j+1][0] != '*' and tokens[j+1][0] != '$')))
			push_alert(alerts, "Flush must be followed by an object.", tokens, j);
		if (i == ">>" and
			(j-1 < 0 or tokens[j-1] == "..." or tokens[j-1][0] == ':' or tokens[j-1].back() == '.'))
			push_alert(alerts, "Flush must be preceded by only one object.", tokens, j);
		if (i[0] == '#' and i != "#include" and i != "#const")
			push_alert(alerts, "only #include, or #const are allowed as builder instruction", tokens, j);
		
		if (tokens[j] == "#const") {
			if (j-3 >= 0 and tokens[j-1][0] == '*' and tokens[j-2] == ">>") {}
			else
			push_alert(alerts, "#const must be use only in object initializations", tokens, j);
		}
	}
		
	
		
	// checking env correctness
	for (int j=0; j<tokens.size(); j++) { // TBA
			
	}
	if (alerts.size() > 0) {
		firstinclusion = false;
		return 0;
	}
				
	log("************* COMPILING *************");
	
	objcts["undefined"] = 2; //undefined is a native object
							 //2 -> native
							 //1 -> normal
	map<string,int> ties; //mark the position of the declared objects 
						// (this will ensure simple obj. are used only after their declaration)
	for (auto l : native_functions)
		objcts[l] = 1;
	
	
	vector<string> location; //mapping stack of environments during complation
	
	// first routine: registering all hard and runtime objects
	for (int j=0; j<tokens.size(); j++) {
		string& i = tokens[j];
		
		flog("<> " + to_string(j) + " " + i);
		
		//mapping locations
		if (i.back() == ':') location.push_back(unpostfix(i)); //marking canonical function environment
		else if (i[0] == ':') {
			location.pop_back();
		}
		else if (i[0] == '{') {
			string uid = "$"+uuid();
			i += uid;
			location.push_back(uid); //mapping brackets environment
		}
		else if (i == "}") location.pop_back();
		
		rlog("%env = " + interpoint(location));
			
		//modifying tokens
		if (i.back() == ':') {
			string f = interpoint(popped(location),unpostfix(i));
			
			if (objcts.find(f) != objcts.end()) {
				push_alert(alerts,"Object "+i+" has been already declared one or more times",tokens,j, true);
			}
			
			cmp.push_back(f + ":");
		}
		else if (i[0] == ':') {
			string f = interpoint(location,unprefix(i));
			cmp.push_back(":"+f);
			objcts[f] = 1;
		}
		else if (i[0] == '*' or i[0] == GOTOCHAR) {
			string attribute = string(1,i[0]);
			string f = interpoint(location,unprefix(i));
			
			if (objcts.find(f) != objcts.end()) 
				push_alert(alerts,"Object "+unprefix(i)+" has already been declared",tokens,j, true);
			
			if (attribute == "*") {
				slog("Tie for '" + f + "' : " + to_string(j));
				ties[f] = j; //ties works on variables only
			}
			
			//inline declaration fix ...
			
			cmp.push_back(attribute + f); //const fix
			objcts[f] = 1;
		}
		else {
			cmp.push_back(i);
		}
	}
	
	spacelog();
	
//	tokens = cmp;
//	cmp.clear();
//	for (int i=0; i<tokens.size(); i++) {
//		if (i > 0 and tokens[i-1] == "$" and tokens[i][0] == '{') {
//			cmp.push_back(".");
//		}
//		cmp.push_back(tokens[i]);
//	}
	
	tokens = cmp;
	cmp.clear();
	// second routine referencing rightly object uses
	vector<string> stack; //stack of the iter of function the compilation is in (es.: [root][roo.foo][root.foo.fee])
	for (int j=0; j<tokens.size(); j++) {
		
		string i = tokens[j];
		
		flog(">< " + to_string(j) + " " + i);
		
		if (i.back() == ':') {
			stack.push_back(unpostfix(i));
			cmp.push_back(i); continue;
		}
		if (i[0] == ':') {
			stack.pop_back();
			cmp.push_back(i); continue;
		}
		
		if (i[0] == '{') {
			i.insert(1, stack.back() + ".");
		}

		if (i[0] == '$' or i[0] == '%') {
			vector<string> ll = splitbypoint(i);
			for (int l=0; l<ll.size(); l++)
				if (l == 0) cmp.push_back(ll[l]);
				else cmp.push_back("." + ll[l]);
			continue;
		}
			
		if (false
		or i[0] == '@'
		or i[0] == '%'
		or i[0] == '.'
		or i[0] == '#'
		or isKeyword(i) or i[0] == '{' //to manage exotic management of sessions ( {$123 )
		or is_number(i)
		or i[0] == '*'
		or is_quoted(i)
		or is_native_function(unprefix(i))
		or i[0] == GOTOCHAR
		or i[0] == '\\'
		or i == "<" or i == ">"
		) {
			cmp.push_back(i);
			continue; 
		}
				
		string prefix = "";
		string f = i;
		if (i[0] == '-' or i[0] == THREADCHAR or i[0] == REFCHAR) {
			prefix = string(1,i[0]);
			f = unprefix(i);
		}
		string radix = splitbypoint(f)[0];
		
		
		string sf = "";

		vector<string> tiles = splitbypoint(f);
		string pillar = "";
		
//		for (int l=0; l<tiles.size(); l++) { //no static refer allwoed in this way
		for (int l=tiles.size()-1; l>=0; l--) { // check all possibilities from hard to soft -->
												//this allows also to refer static objects in other env.
			pillar = interpoint(vector<string>(tiles.begin(), tiles.begin()+l+1));
			sf = get_object_scope(pillar, splitbypoint(stack.back()), objcts, reg__libraries, alerts);
			if (sf != "") {
				log("- " + pillar);
				break;
			}
		}
		
		if (sf == "") {

			string special_case_for_std_libs = "";
			if (contains(STD_LIBS, radix))
				special_case_for_std_libs = " ('" + radix + "' is a standard library included by default, run --light to manually include std libraries).";

			push_alert(alerts, "Object `"+ f + "` (at least: `" + radix + "`) does not exist."
				+ special_case_for_std_libs, tokens, j);
			slog(".. [no radix found]");
		}
		else {
			slog(".. [radix] " + sf);
		}
		
			//ties parenthesis check
			if (ties.find(sf) != ties.end())
				if (j < ties[sf])
					push_alert(alerts,"Object "+ i +" is referred before declaration",tokens,j);
		
		if (sf == "") cmp.push_back(prefix + f); //just to garant the cmd code is readable despite the error (using f instead of sf)
		else
		cmp.push_back(prefix + sf); //real step needed
		
		string runtimepart = f.substr(pillar.size(), f.size() - pillar.size());
		
		slog("... [runtime part] " + runtimepart);
		
		if (runtimepart != "")
		for (auto l : splitbypoint(unprefix(runtimepart)))
			cmp.push_back("." + l);
	}
	tokens = cmp;
	
	//marking consts
	map<string,int> consts;
	for (int i=1; i<tokens.size(); i++) {
		if (tokens[i] != "#const") continue;
		string f = unprefix(tokens[i-1]);
		if (consts.find(f) == consts.end())
			consts[f] = i-1;
		else
			push_alert(alerts, "Const object `"+ f + "` can be declared as const only once.", tokens, i);
	}
	
	map<string,int> flushestoconsts;
	for (int i=0; i+2<tokens.size(); i++) {
		if (tokens[i] == ">>") {
			
			string f = tokens[i+1][0] == '*' ? unprefix(tokens[i+1]) : tokens[i+1];
			
			if (tokens[i+2] == "#const") {
				if (flushestoconsts.find(f) == flushestoconsts.end())
					flushestoconsts[f] = 0;
				else
					push_alert(alerts, "Const object `"+ f + "` can be initialized only once.", tokens, i);
			}
			else {
				if (flushestoconsts.find(f) != flushestoconsts.end())
					push_alert(alerts, "Const object `"+ f + "` can be initialized only once.", tokens, i);
			}
		}
	}
	
	
	//adding automatic ruturn at the end of functions
	cmp.clear();
	vector<int> current;
	for (int i=0; i<tokens.size(); i++) {
			if (tokens[i][0] == '{') {
				if (i > 0 and contains(OPERATORS, unprefix(tokens[i-1])))
					current.push_back(1);
				else current.push_back(0);
			}

			if (current.size() > 0 and current.back() == 1) {
				if (tokens[i] == "-return" or tokens[i] == "return") {
					cmp.push_back("-superreturn");
					continue;
				}
			}
		
		if (tokens[i][0] == ':' and i-1 >= 0) {
			if (tokens[i-1] != "return" and tokens[i-1] != "-return") 
				cmp.push_back("-return");
		}
		else if (tokens[i] == "}" and i-1 >= 0) {
//			cout<<"---> "<<tokens[i]<<endl;
			if (tokens[i-1] != "return" and tokens[i-1] != "-return")
				cmp.push_back("-return");
		}
		cmp.push_back(tokens[i]);
		
			if (tokens[i] == "}") 
				current.pop_back();
	}
	tokens = cmp;
	
	//adding #staticend to #static/& instructions (#staticend is needed since in runtime #static instr. are ignored)
	cmp.clear();
	bool staticopen = false;
	bool statictoclose = false;
	for (int i=0; i<tokens.size(); i++) {
		string t = tokens[i];
		
		if (t == STATIC_TOKEN) staticopen = true;
		
		if (staticopen) {
			// each case when the highlighted token is the last of a phrase
			// ATTENTION: this elfe if should stay in this precise order!
			if ((t[0] == '-' or t[0] == THREADCHAR) and i+1 < tokens.size() 
				and tokens[i+1][0] != '-' and tokens[i+1][0] != THREADCHAR) {
				statictoclose = true;
			}
			else if (t[0] == '.' and i+1 < tokens.size() and tokens[i+1][0] != '.') {
				statictoclose = true;
			}
			else if (i+1 < tokens.size() and tokens[i+1] == "-return"/* and t[0] != '-'*/) {
				statictoclose = true;
			}
			else if (i+1 < tokens.size() and tokens[i+1] == STATIC_TOKEN and staticopen) {
				statictoclose = true;
			}
			else if (t[0] == '*' and i>0 and tokens[i-1] == ">>") {
				statictoclose = true;
			}
			else if (i>0 and tokens[i-1] == ">>" and i+1<tokens.size() and tokens[i+1][0] != '.') {
				statictoclose = true;
			}
			else if (t[0] == '*') {
				statictoclose = true;
			}
			else if (i+1<tokens.size() and tokens[i+1].back() == ':') {
				statictoclose = true;
			}
		}
		
		cmp.push_back(tokens[i]);
		if (staticopen && statictoclose) {
			cmp.push_back("#staticend");
			staticopen = false;
			statictoclose = false;
		}
	}
	tokens = cmp;
	
	rlog("CMP = " + vector_to_string(tokens,true));

#ifdef DEVELOPER	
	write_file("cmp.txt", vector_to_text(tokens) + "\n", !firstinclusion, false);
#endif	

	firstinclusion = false;
	return 0;
}







