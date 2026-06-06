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

vector<string> parse (string text) {
	vector<string> tokens;
	string token = "";
	
	//C is the simple comment of one line, CI the interline comment
	bool comment = false;
	char C = ';', CIo = '(', CIc = ')';
	char commenter; //
	
	bool quoted = false;
	char quoter;
	
	bool escaped = false;
		
	for (int j=0; j<text.size(); j++) {
		
		auto i = text[j]; 
				
		if (!comment)
		{
			if (!quoted and (i == C or i == CIo)) {
				if (token != "") tokens.push_back(token); token = ""; //new: if a inline comment starts the current token is completed
				comment = true; commenter = i; continue;}
			
			if (!quoted and (i == ' ' or i == '\n' or i == '\t' or i == '\r')) {
				if (token != "") tokens.push_back(token);
				token = "";
				continue;
			}			
			
			//if in quote and there is an escape (\)
			if (quoted and i == '\\' and !escaped) {escaped = true; continue;}
			
													// the case when it's a " or ' or ` but it's not the quoter should not be considered
			if ((i == '\'' or i == '"' or i == '`') and !(quoted and i != quoter) and !escaped)
			{
				quoted = !quoted;
				quoter = i;
				
				//new optimization: when quote are opened or closed a token is always concluded: no need for a space to notice that
				if (!quoted) { // finished quoting
					if (token != "") tokens.push_back(token+i);
					token = "";
				}
				else { //started quoting
			if (token != "@") {
					if (token != "") tokens.push_back(token);
					token = "";
			}
					token += i;
				}
				continue; 
				//
			}
			
			if (escaped) {
				if (i == 'n') token += "\n";
				else if (i == 't') token += "\t";
				else if (i == '\\') token += "\\";
				else if (i == '\'') token += "'";
				else if (i == '"') token += "\"";
				else if (i == '\'') token += "'";
				else if (i == '`') token += "`";
				else token += "";
			}
			else token += i;
			
			escaped = false;
		}
		else
		{
			if (i == '\n' and commenter == C) comment = false;
			else if (i == CIc and commenter == CIo) comment = false;	
		}
	}
	if (token != "") tokens.push_back(token);
	
//	cout<<vector_to_string(tokens,true)<<endl;
	return tokens;
}

/* split one token in more tokens if no space has been written */
vector<string> post_parse (vector<string> tokens) {
	vector<string> newtokens;
	
	for (auto i : tokens) 
	{
//		cout<<"--> "<<i<<endl;
		
		if (is_quoted(i)) {
			newtokens.push_back(i);
			continue;
		}
		
		vector<string> retokens_current = splitbyset(i, KEYWORDS, true);
			
		retokens_current = remove_empty_tokens(retokens_current);
			
		for (auto j : retokens_current) newtokens.push_back(j);
	}
	
	// new 05.08.2024 : introduction of the intoken comment (comment of just one token)
	char INTOKENCOMMENT = '§';
	vector<string> tnitc = newtokens;
	newtokens.clear();
	for (auto it = tnitc.begin(); it != tnitc.end(); ++it) {
		
		auto l = *it;
//		cout<<l<<" - "<<(int)l[0]<<" - "<<(l.size() > 1 ? (int)l[1] : 0)<<endl;
		
		if (l.size() > 1 and (int)l[0] == -62 and l[1] == INTOKENCOMMENT) {
			if (it+1 != tnitc.end() and is_quoted(*(it+1)))
				++it;
			continue;
		}
		
		newtokens.push_back(l);
	}
			
//	cout<<vector_to_string(newtokens,true)<<endl;
	return newtokens;
}

/* old */

// string removecomments (string text) {
//	char OPEN_INLINE = ';';
//	char CLOSE_INLINE = '\n';
//	
//	string polished = "";
//	int comment = 0;
//	
//	for (auto i : text) {
//		if (i == OPEN_INLINE) comment = 1;
//		if (i == CLOSE_INLINE) comment = 0;
//		
//		if (comment == 0) polished += i;
//	}
//	
//	return polished;
//}

