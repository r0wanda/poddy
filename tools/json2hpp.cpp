#include <regex>
#include <string>
#include <sstream>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

int main(int argc, char **argv) {
	if (argc < 3) {
		std::cerr << "not enough args\nusage: json2hpp <name> <file>" << std::endl;
		return 1;
	}
	std::string srcF(argv[2]);
	std::ifstream file(srcF + ".json");
	std::string name(argv[1]);
	nlohmann::json j;
	file >> j;
	file.close();

	std::string dump = j.dump();
	std::ostringstream ss;
	ss << std::showbase << std::setfill('0') << std::setw(4) << std::hex;
	for (const char ch : dump) {
		ss << (int)ch << ",";
	}
	std::string out = ss.str() + "0x00";
 
	#define tmpl "#include \"%s.hpp\"\n" \
	"const unsigned char _%s[%lu] = {%s};\n" \
	"nlohmann::json %s() {\nstatic const nlohmann::json __%s = nlohmann::json::parse(_%s, _%s + %lu);\n" \
	"return __%s;\n" \
	"}"
	const size_t sz = sizeof(char) * (sizeof(tmpl) + srcF.size() + name.size() * 6 + out.size() + 128 /* for dump.size */);
	char *outs = static_cast<char*>(malloc(sz));
	if (!outs) return 1;
	const char *cn = name.c_str();
	snprintf(outs, sz, tmpl, srcF.c_str(), cn, dump.size() + 1, out.c_str(), cn, cn, cn, cn, dump.size(), cn);
	std::ofstream outf(name + ".cpp");
	outf << outs;
	outf.close();
	return 0;
}
