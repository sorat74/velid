/* import_code is only called directly from function 'attach' and from 'import_code' itself.
   The function will progressively add code imported into the vector 'outtokens' passed as param. */
void import_code (string file, string overalias, vector<string>& outtokens, vector<alert_struct>& outalerts, bool direct_code_passed) {
	log("IMPORTING "+file+"");
		
	string sourcecode = !direct_code_passed ? read_file(fix_uri(file)) : file;
		
	if (sourcecode == "") {
		push_alert(outalerts, "Sourcecode "+ file +" is empty or does not exist.", outtokens, -1);
		return;
	}
	vector<string> tokens = parse(sourcecode);
	
//	cout<<vector_to_string(tokens,true)<<endl;
	
	if (tokens.empty()) {
		push_alert(outalerts, "Sourcecode "+ file +" is empty code", outtokens,-1);
		return;
	}
	tokens = post_parse(tokens);
		
	if (tokens[0] == "#filename") {
		push_alert(outalerts,"#filename cannot be put as first token, but only after its subject",tokens, 0);
		return;
	}
	
	// Alias
		string alias = overalias;
		
		if (overalias == "") {
			for (int i=0; i+1<tokens.size(); i++) {
				
				if (tokens[i+1] == "#filename") {
					if (!is_quoted(tokens[i])) {
						push_alert(outalerts,"Unquoted alias not supported", tokens,i+1);
						return;
					}
					
					alias = unquote(tokens[i]); 
					
					//erase pre-processor tokens '#filename <name>'
						tokens.erase(tokens.begin()+i);
						tokens.erase(tokens.begin()+i);
					
					break;
				}
			}
			if (alias == "") {
				push_alert(outalerts,"Included codes must contain an uuid alias",tokens,-1);
				return;
			}
		}
		else
		{
			for (int i=0; i+1<tokens.size(); i++) {
				if (tokens[i+1] == "#filename") {
					tokens.erase(tokens.begin()+i);
					tokens.erase(tokens.begin()+i);
					break;
				}
			}
		}
	
	log("Found uuid '"+alias+"'");
	
	if (reg__libraries.find(alias) != reg__libraries.end()) {
		log("Importing '"+file+"' as rejected ("+alias+" uuid alias already used)");
		return;
	}
	
	
	tokens.insert(tokens.begin(),alias+":");
	tokens.push_back(":"+alias);
		
	reg__libraries[alias] = 1;
	log_libs();
		
	
	log("Getting nested includes of "+alias);	
	vector<string> nested_imports;
	
	for (int i=0; i+1<tokens.size(); i++) {
		if (tokens[i+1] != "#include") continue;
		
		if (!is_quoted(tokens[i])) {
			push_alert(outalerts,"Misuse of #include command",tokens,i);
			continue;
		}
		nested_imports.push_back(unquote(tokens[i]));
		i++;
	}
		
	for (auto i : nested_imports) {
		log("-> "+i);
		import_code(i,"",outtokens,outalerts, false);	
	}
	if (nested_imports.empty()) log("No other includes");
	
//	tokens = remove_includes(tokens);
	log("IMPORTED: "+vector_to_string(tokens,true) + " (length = " + to_string(tokens.size())+")");
		
	for (auto i : tokens) outtokens.push_back(i);
}
