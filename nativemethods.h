object* invoke_native_method (string method, object* w_, int& cursor,
								vector<string>& cd, stacktrace sttr, bool pre) {
	
	object* r = UNDEFINED;
	vector<object*> w = getValues(w_, false);
//	for (auto& i : w) cout<<"--"<<i<<endl;
	
	log("NATIVE METHOD " + method);
	if (method == "echoln" or method == "echo" or method == "echolln") {
//		or method == "oecho" or method == "oecholn" or method == "oecholln") {
			
//		bool full = method[0] == 'o';
		
		log("### OUTPUT ###");
		if (!w.empty()/* and !full*/) {
			for (auto& l : w) cout<<l->str();
		}
		else {
			cout<<w_->str();
		}
			
		if (method == "echoln") cout<<endl;
		if (method == "echolln") cout<<endl<<endl;
	}
	else if (method == "goto") {
		int g = w[0]->fn.a;
		log("### GOTO ###: " + to_string(g));
		cursor = g; //the run continue will then skip the %<label>
	}
	else if (method == "pause") {
		string x;
		getline(cin,x);
	}
	
	else if (method == "vector") {
		
		if (w.empty()/* and w_ != UNDEFINED*/) {
			emp(w_);
			r = new object(vector<object*>{ w_ });
		}
		else {
			for (auto& l : w) emp(l);
			r = new object(w);
		}
	}
	else if (method == "pack") { // -pack
		if (w.empty()) {
			r = pack(w_);
			emp(w_);
		}
		else {
			r = pack(w);
			for (auto& l : w) emp(l);
		}
	}
	else if (method == "toMap") {
		return UNDEFINED;
	}
	else if (method == "delete") {
		object* from = NULL;
		object* what = NULL;
		for (auto l : w[0]->sub) {
			from = l.second;
			what = l.first;
		}
		
		auto where = from->sub.find(what);
		
		damp(where->first);
		damp(where->second);
		damp(where->second);
		damp(where->first);
		
		from->sub.erase(where);
		
//		cout<<"From: "<<from->str()<<endl;
//		cout<<"What: "<<what->str()<<endl;
		
		return UNDEFINED;
	}
	else if (method == "type") {
//		if (w[0]->bar.size() > 0) return new object("vector");
		if (w[0]->sub.size() > 0) return new object("map");
		return new object("string");
	}
	else if (method == "isconst") {
		return new object(w.size() > 0 and w[0]->isconst ? string("1") : string("0"));
	}
	else if (method == "exit") {
		exit(0);
	}
	else if (method == "owners") {
		//get how many reference an object has
		r = new object(to_string(w[0]->owners));
	}
	else if (method == "address") {
		//get how many reference an object has
		r = new object(streamstring(w[0]));
	}
	else if (method == "return") { // -return
//		log("RETURNING");
		
		object* returnkey = new object("0");

		r = /*w_->bar.size() > 1 or */w_->sub.size() > 1
			? w_
//			: (!w_->bar.empty() ? w_->bar[0] : w_->sub[returnkey]);
			: w_->sub[returnkey];
		emp(r);
		
		delete returnkey;
		log("RETURN: " + r->str());
	}
	else if (method == "run") { // -run
		string fna = w[0]->fn.function_name;
		if (fna == "") {
			flog("Indirect call of " + fna + "aborted: not a function");
			return r;
		}
		flog("Indirect call of " + fna);
		
		vector<object*> lambda_params(w.begin() + 1, w.end());
		for (auto l : lambda_params) 
			emp(l);
//			cout<<l->str()<<endl;
		mutex__action.unlock();
		object* lambda_params_box = new object(lambda_params);
		r = run(cd, w[0]->fn, lambda_params_box, 0, sttr, false).returning; //fix allow also <run [*]
		mutex__action.lock();
		
//		emp(r); // [*] //seems to not be needed
		damp(lambda_params_box);
	}
	else if (method == "tostring" or method == "string.concat") {
		string s = "";
		for (auto& l : w) s += l->str();
		r = new object(s);
	}
	else if (method == "vson.stringify") {
		r = new object(w[0]->str());	
	}
	else if (method == "string.popped") {
		r = new object(w[0]->value.substr(0, w[0]->value.size()-1));
	}
	else if (method == "string.reverse") {
		string s = w[0]->str();
		string rs = s;
		reverse(rs.begin(), rs.end());
		
		r = new object(rs);
	}
	else if (method == "clone") {
		r = w[0]->clone();
	}
	else if (method == "eq") {
		bool eq = true;
		string one = w[0]->str();
		
		for (auto& l : w) {
			eq &= (l->str() == one);
		}	
		
//		cout << "Eq: " << eq << endl;
			
		r = new object(eq ? "1" : "0");
	}
	else if (method == "not") {
		bool ev = true;
		
		if (w.size() == 0) ev = false;
		else {
			if (w[0]->str() == "0" or w[0]->str() == "") ev = false;			
		}
		
		r = new object(!ev ? "1" : "0");
		
//		cout << "-------> " << r->str() << endl;
	}
	else if (method == "import") {
		for (auto l : w) {
			attach(l->value, l->value, false, false, false);
			r = tfind_obj(l->value, sttr);
			emp(r);
		}
	}
	else if (method == "launch") {
		for (auto l : w) {
			string alias = l->value + "__" + uuid();
			attach(l->value, alias, false, false, false);
			object* launcher = tfind_obj(alias, sttr);
			mutex__action.unlock();
			r = run(cd, launcher->fn, w_, false, sttr, pre).returning;
			mutex__action.lock();
			emp(r);
		}
	}
	else if (method == "await") {
		for (auto& k : w)
			if (is_number(k->value)) {
				int tid = stoi(k->value);
//				cout<<"LOCKA"<<endl;
				mutex__thread.lock();
				auto target = threadspool.find(tid);
				bool isrunning = target != threadspool.end();
				mutex__thread.unlock();
				if (isrunning) {
					target->second.threadptr->join();
				}
//				cout<<"UNLOCKA"<<endl;
			}
	}
	else if (method == "sleep") {
		if (is_number(w[0]->value)) {
			std::this_thread::sleep_for(std::chrono::milliseconds(stoi(w[0]->value)));
		}
	}
	else if (method == "stop") {
		for (auto& k : w)
			if (is_number(k->value)) {
				int tid = stoi(k->value);
//				cout<<"LOCKF"<<endl;
				mutex__thread.lock();
				auto target = threadspool.find(tid);
				bool isrunning = target != threadspool.end();
				mutex__thread.unlock();
//				cout<<"UNLOCKF"<<endl;
				if (isrunning) {
					target->second.state = THREAD_STATE__PENDING_STOP;
				}
			}
	}
	else if (method == "math.square") {
		string content = w[0]->str();
		if (is_number(content)) {
			double number = stod(content);
			double square = number * number;
			r = new object(no_trailing_0(to_string(square)));
		}
	}
	else if (method == "sum" or method == "math.sum") {
		double sum = 0;
		for (auto& l : w) {
			string content = l->str();
			if (!is_number(content)) return r;
			sum += stod(content);
		}
		string str = no_trailing_0(to_string(sum));
		r = new object(str);
	}
	else if (method == "damp") {
		damp(w[0]);
		return UNDEFINED;	
	}
	else if (method == "emp") {
		emp(w[0]);
		return UNDEFINED;	
	}
	else if (method == "push") {
		
		if (w[0]->sub.empty()) {
			return UNDEFINED;			
		}
				
		object* obj_to = w[0]->sub.begin()->first;
		object* obj_what = w[0]->sub.begin()->second;
		
		object* key = new object(to_string(obj_to->sub.size()));
		obj_to->sub[key] = obj_what;
		
		emp(obj_what); // is it enough? don't know... but it seems to work
		emp(key); emp(obj_what);
		
		emp(obj_to);
		r = obj_to;
	}	
	else if (method == "pop") {
		if (w[0]->sub.empty()) {
			return UNDEFINED;			
		}
		
		int thesize = w[0]->sub.size();
		int theindex = thesize - 1;
		object* theobject = new object(to_string(theindex), "NOREG");
		
		auto thepos = w[0]->sub.find(theobject);
		if (thepos == w[0]->sub.end()) {
			return UNDEFINED;	
		}
		
		w[0]->sub.erase(thepos);
		damp(thepos->first);
		damp(thepos->first);
		damp(thepos->second);
		damp(thepos->second);
		
		delete theobject;
		return UNDEFINED;
	}
	return r;
	
	// N.B. r is object* and not object*&
}
