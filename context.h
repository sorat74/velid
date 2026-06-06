object* getContext(string ui, stacktrace& sttr, object*& params, Iterator* it, object*& filler, bool special, bool create, vector<object*>& w) {
	if (ui == "par") {
		emp(params);
		return params;
	}
	else if (ui == "it") {
		if (it->it == NULL) {
			return UNDEFINED;
		}	
		else {
			emp(it); 
			return it->it;
		}
	}
	else if (ui == "i") {
		if (it->it == NULL) {
			return UNDEFINED;
		}	
		else {
			emp(it); 
			object* key = new object("value", "NOREG");
			object* r = it->it->sub[key];
			delete key;
			emp(r);
			damp(it->it);
			return r;
		}
	}
	else if (ui == "index") {
		if (it == NULL) {
			return UNDEFINED;
		}	
		else {
			filler = new object(to_string(it->index));
			return filler;
		}
	}
	else if (ui == "whole") {
		filler = new object(it->whole);
		return filler;
	}
	else if (ui == "here") {
		object*& here = filler;
		
		here = new object("");
		heapput(here->sub,"function_name",sttr.back().function_name);
		
		object* velid_stacktrace = new object("");
		
		for (int l=0; l<sttr.size(); l++)
			velid_stacktrace->sub[new object(to_string(l))] = new object(sttr[l].function_name);
			
		here->sub[new object("stacktrace")] = velid_stacktrace;					
		
				object* zis = new object("");
				zis->fn.a = sttr.back().a;
				zis->fn.b = sttr.back().b;
				zis->fn.function_name = sttr.back().function_name;
				here->sub[new object("this")] = zis;
		
		return here;
	}
	else if (ui == "this") {
		object*& zis = filler;
		zis = new object("");
		zis->fn.a = sttr.back().a;
		zis->fn.b = sttr.back().b;
		zis->fn.function_name = sttr.back().function_name;
		
		return zis;
	}
	else {
		return UNDEFINED;
	}
}

//fix: is mutex needed? heap mutex? object mutex? other?
// since params are copied by address value, it's not possible to 
object*& getReference (string ui, stacktrace& sttr, object*& params, Iterator* it, object*& filler, bool special, bool create, vector<object*>& w) {
					
	object* key = new object(ui);
	
	if (params->sub.find(key) != params->sub.end()) {
		filler = params->sub[key];
		emp(filler);
		delete key;
		return filler;
	}
	else {
		if (!create) {
			delete key;
			return UNDEFINED;
		}
		else {
			params->sub[key] = new object("");
			return params->sub[key];				
		}
	}
}
