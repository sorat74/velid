const string THREAD_TAG_MARKER = "€";

struct env {
	string function_name;
	string type; //threaded (1) or not (0)
	string thread_id = "";
	int a = -1;
	int b = -1;
};
typedef vector<env> stacktrace;

string getThreadOwner (string static_name, stacktrace sttr) {
	string object_location = poppedinterpoint(splitbypoint(static_name));
	for (auto& l : sttr) {
		if (l.function_name != object_location) continue;
//		log("Found!! " + l.thread_id);
		return l.thread_id;
	}
	return "";
}

// threaded find object : whether find_obj merely search an object from its name in the heap, tdinf_obj search in the heap calculating the complete threaded name
object*& tfind_obj (string static_name, stacktrace sttr, bool acceptundefined) {
	log("Searching for --> " + static_name);

//	bool compile_detection = objcts.find(static_name) != objcts.end();
//	cout<<static_name<<" is compiled "<<compile_detection<<endl;
		
	string tt = getThreadOwner(static_name, sttr);

	if (tt != "") {
		string runtime_name = static_name + "." + THREAD_TAG_MARKER + tt;
		
	 	log("Pro for --> " + runtime_name); //N.B.: this log will appear even for 
														 //native methods since it's used there to check if it's native or not
		log_objects();
		object*& r = find_obj(runtime_name).first;
		if (r != UNDEFINED or acceptundefined) {
			flog("Runtime found --> " + runtime_name);
			return r;	
		}
		else {
			log("Runtime unexpected-ish undefined");
		}
	}

	object*& rr = find_obj(static_name).first;
	flog((string)(rr == UNDEFINED ? "Undefined" : "Static") + " found --> " + static_name);
	return rr;
}

object*& tfind_obj (string static_name, stacktrace sttr) {
	return tfind_obj(static_name, sttr, false);
}

//rigid
map<string, pile>::iterator tfind_pile (string static_name, stacktrace sttr) {
	string tt = getThreadOwner(static_name, sttr);	
	string definitive_name = tt == ""
		? static_name
		: static_name + "." + THREAD_TAG_MARKER + tt;	
	auto r = o.find(definitive_name);
	if (r == o.end()) ralert("Pile expired");
	return r;
}

// MODE 1 

pair<object*&, bool> getSub (object* parent, string stringkey, bool create) {
	object* key;
	
	// see (A)
	if (!create) key = new object(stringkey, (string)"NOREG");
	else {
	key = new object(stringkey);
	}
	
	bool notfound = parent->sub.find(key) == parent->sub.end(); //not existing or already existing?
//	cout<<stringkey<<" found? "<<!notfound<<endl;
	object*& r = !create and notfound
		? UNDEFINED
		: parent->sub[key];
		
//	if (create == true and notfound) r = UNDEFINED;
	if (create == true and notfound) {
		r = new object(""); //bug fix 07.07.2024
		r->owners = parent->owners; //since the created object is inside another one
	}
	
	// (A) // !notfound = already_existed
	if (!create or !notfound) delete key; //the ausiliar key to find the target is deleted at the end of the research if create = false or the key already be there previously
	else key->owners = parent->owners; //since the created object is inside another one
//	cout<<"!!!!!"<<parent->owners<<endl;
//	cout<<"PART"<<parent->str()<<endl;
	return make_pair(ref(r), notfound && create);
}

pair<object*&, bool> getSub (object* parent, string key) {
	return getSub (parent, key, false);
}
