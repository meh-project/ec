#ifndef MINI_JSON_HPP
#define MINI_JSON_HPP

#include <cstdint>
#include <cstddef>
#include <cctype>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <sstream>

#ifndef JSON_NOEXCEPTION
#define JSON_NOEXCEPTION 1
#endif

namespace nlohmann {
	enum value_t {
		json_null = 0,
		json_bool = 1,
		json_int = 2,
		json_string = 3,
		json_array = 4,
		json_object = 5
	};

	class json {
	private:
		value_t kind_;
		bool bool_val_;
		int64_t int_val_;
		std::string str_val_;
		std::vector<json>* arr_val_;
		std::map<std::string, json>* obj_val_;

	public:
		json() : kind_(json_null), bool_val_(false), int_val_(0), arr_val_(nullptr), obj_val_(nullptr) {}
		static json make_bool(bool b) {
			json j;
			j.kind_ = json_bool;
			j.bool_val_ = b;
			return j;
		}
		static json make_int(int64_t v) {
			json j;
			j.kind_ = json_int;
			j.int_val_ = v;
			return j;
		}
		json(const char* s) : kind_(json_string), bool_val_(false), int_val_(0), str_val_(s), arr_val_(nullptr), obj_val_(nullptr) {}
		json(const std::string& s) : kind_(json_string), bool_val_(false), int_val_(0), str_val_(s), arr_val_(nullptr), obj_val_(nullptr) {}
		json(const json& o)
			: kind_(o.kind_), bool_val_(o.bool_val_), int_val_(o.int_val_),
			  str_val_(o.str_val_), arr_val_(nullptr), obj_val_(nullptr) {
			if (o.arr_val_ != nullptr) { arr_val_ = new std::vector<json>(*o.arr_val_); }
			if (o.obj_val_ != nullptr) { obj_val_ = new std::map<std::string, json>(*o.obj_val_); }
		}
		~json() {
			if (arr_val_ != nullptr) { delete arr_val_; arr_val_ = nullptr; }
			if (obj_val_ != nullptr) { delete obj_val_; obj_val_ = nullptr; }
		}
		json& operator=(const json& o) {
			if (this != &o) {
				if (arr_val_ != nullptr) { delete arr_val_; arr_val_ = nullptr; }
				if (obj_val_ != nullptr) { delete obj_val_; obj_val_ = nullptr; }
				kind_ = o.kind_;
				bool_val_ = o.bool_val_;
				int_val_ = o.int_val_;
				str_val_ = o.str_val_;
				if (o.arr_val_ != nullptr) { arr_val_ = new std::vector<json>(*o.arr_val_); }
				if (o.obj_val_ != nullptr) { obj_val_ = new std::map<std::string, json>(*o.obj_val_); }
			}
			return *this;
		}
		bool operator==(const json& o) const {
			return kind_ == o.kind_ && bool_val_ == o.bool_val_ && int_val_ == o.int_val_ && str_val_ == o.str_val_;
		}

		static json array() {
			json j;
			j.kind_ = json_array;
			j.arr_val_ = new std::vector<json>();
			return j;
		}

		static json object() {
			json j;
			j.kind_ = json_object;
			j.obj_val_ = new std::map<std::string, json>();
			return j;
		}

		bool is_null() const { return kind_ == json_null; }
		bool is_boolean() const { return kind_ == json_bool; }
		bool is_number_integer() const { return kind_ == json_int; }
		bool is_string() const { return kind_ == json_string; }
		bool is_array() const { return kind_ == json_array; }
		bool is_object() const { return kind_ == json_object; }

		bool get_bool() const { return bool_val_; }
		int64_t get_int() const { return int_val_; }
		const std::string& get_string() const { return str_val_; }

		void push_back(const json& v) {
			if (arr_val_ == nullptr) { arr_val_ = new std::vector<json>(); }
			kind_ = json_array;
			arr_val_->push_back(v);
		}

		void set(const std::string& key, const json& v) {
			if (obj_val_ == nullptr) { obj_val_ = new std::map<std::string, json>(); }
			kind_ = json_object;
			obj_val_->insert(key, v);
		}

		bool contains(const std::string& key) const {
			return obj_val_ != nullptr && obj_val_->contains(key);
		}

		json* find_key(const std::string& key) {
			if (obj_val_ == nullptr) { return nullptr; }
			auto* p = obj_val_->find(key);
			return p != nullptr ? &p->second : nullptr;
		}

		std::size_t size() const {
			if (kind_ == json_array && arr_val_ != nullptr) { return arr_val_->size(); }
			if (kind_ == json_object && obj_val_ != nullptr) { return obj_val_->size(); }
			return 0;
		}

		const json& at(std::size_t idx) const {
			return (*arr_val_)[idx];
		}

		std::string dump() const {
			std::ostringstream os;
			write_to(os);
			return os.str();
		}

		void write_to(std::ostringstream& os) const {
			if (kind_ == json_null) {
				os << "null";
			} else if (kind_ == json_bool) {
				os << (bool_val_ ? "true" : "false");
			} else if (kind_ == json_int) {
				os << int_val_;
			} else if (kind_ == json_string) {
				os << '"' << str_val_ << '"';
			} else if (kind_ == json_array && arr_val_ != nullptr) {
				os << '[';
				for (std::size_t i = 0; i < arr_val_->size(); ++i) {
					if (i > 0) { os << ','; }
					(*arr_val_)[i].write_to(os);
				}
				os << ']';
			} else if (kind_ == json_object) {
				os << '{';
				os << '}';
			}
		}

		static void skip_ws(const std::string_view& s, std::size_t& pos) {
			while (pos < s.size() && std::isspace(static_cast<int>(s[pos]))) {
				pos += 1;
			}
		}

		static std::string parse_str(const std::string_view& s, std::size_t& pos) {
			std::string out;
			if (pos < s.size() && s[pos] == '"') { pos += 1; }
			while (pos < s.size() && s[pos] != '"') {
				out.push_back(s[pos]);
				pos += 1;
			}
			if (pos < s.size() && s[pos] == '"') { pos += 1; }
			return out;
		}

		static json parse_val(const std::string_view& s, std::size_t& pos) {
			skip_ws(s, pos);
			if (pos >= s.size()) { return json(); }
			char c = s[pos];
			if (c == '"') {
				return json(parse_str(s, pos));
			}
			if (c == 't') {
				pos += 4;
				return json::make_bool(true);
			}
			if (c == 'f') {
				pos += 5;
				return json::make_bool(false);
			}
			if (c == 'n') {
				pos += 4;
				return json();
			}
			if (c == '[') {
				pos += 1;
				json arr = json::array();
				skip_ws(s, pos);
				if (pos < s.size() && s[pos] == ']') { pos += 1; return arr; }
				while (pos < s.size()) {
					arr.push_back(parse_val(s, pos));
					skip_ws(s, pos);
					if (pos < s.size() && s[pos] == ',') { pos += 1; continue; }
					if (pos < s.size() && s[pos] == ']') { pos += 1; break; }
					break;
				}
				return arr;
			}
			if (c == '{') {
				pos += 1;
				json obj = json::object();
				skip_ws(s, pos);
				if (pos < s.size() && s[pos] == '}') { pos += 1; return obj; }
				while (pos < s.size()) {
					skip_ws(s, pos);
					std::string k = parse_str(s, pos);
					skip_ws(s, pos);
					if (pos < s.size() && s[pos] == ':') { pos += 1; }
					json v = parse_val(s, pos);
					obj.set(k, v);
					skip_ws(s, pos);
					if (pos < s.size() && s[pos] == ',') { pos += 1; continue; }
					if (pos < s.size() && s[pos] == '}') { pos += 1; break; }
					break;
				}
				return obj;
			}
			bool neg = false;
			if (c == '-') { neg = true; pos += 1; }
			int64_t num = 0;
			while (pos < s.size() && std::isdigit(static_cast<int>(s[pos]))) {
				num = num * 10 + (s[pos] - '0');
				pos += 1;
			}
			return json::make_int(neg ? -num : num);
		}

		static json parse(const std::string_view& s) {
			std::size_t pos = 0;
			return parse_val(s, pos);
		}

		static json parse(const char* s) {
			return parse(std::string_view(s));
		}
	};
}

#endif
