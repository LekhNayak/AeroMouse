// Minimal JSON reader for scenario files (no dependencies).
#pragma once
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

namespace json {

struct Value {
  enum Type { Null, Bool, Number, String, Array, Object };
  Type type = Null;
  bool b = false;
  double num = 0;
  std::string str;
  std::vector<Value> items;      // array elements, or object values
  std::vector<std::string> keys; // object keys (parallel to items)

  bool has(const std::string& k) const {
    if (type != Object) return false;
    for (const auto& key : keys)
      if (key == k) return true;
    return false;
  }
  const Value& at(const std::string& k) const {
    if (type == Object)
      for (size_t i = 0; i < keys.size(); ++i)
        if (keys[i] == k) return items[i];
    throw std::runtime_error("missing key: " + k);
  }
  double num_or(const std::string& k, double def) const {
    return has(k) && at(k).type == Number ? at(k).num : def;
  }
  bool bool_or(const std::string& k, bool def) const {
    return has(k) && at(k).type == Bool ? at(k).b : def;
  }
  std::string str_or(const std::string& k, const std::string& def) const {
    return has(k) && at(k).type == String ? at(k).str : def;
  }
};

class Parser {
 public:
  explicit Parser(const std::string& s) : s_(s) {}

  Value parse() {
    Value v = value();
    ws();
    if (i_ != s_.size()) fail("trailing characters");
    return v;
  }

 private:
  [[noreturn]] void fail(const std::string& msg) const {
    size_t line = 1;
    for (size_t k = 0; k < i_ && k < s_.size(); ++k)
      if (s_[k] == '\n') ++line;
    throw std::runtime_error("JSON line " + std::to_string(line) + ": " + msg);
  }
  void ws() {
    while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r'))
      ++i_;
  }
  bool eat(char c) {
    ws();
    if (i_ < s_.size() && s_[i_] == c) {
      ++i_;
      return true;
    }
    return false;
  }
  void expect(char c) {
    if (!eat(c)) fail(std::string("expected '") + c + "'");
  }
  bool word(const char* w) {
    size_t n = std::char_traits<char>::length(w);
    if (s_.compare(i_, n, w) == 0) {
      i_ += n;
      return true;
    }
    return false;
  }

  Value value() {
    ws();
    if (i_ >= s_.size()) fail("unexpected end");
    char c = s_[i_];
    Value v;
    if (c == '{') {
      ++i_;
      v.type = Value::Object;
      if (eat('}')) return v;
      do {
        ws();
        v.keys.push_back(string());
        expect(':');
        v.items.push_back(value());
      } while (eat(','));
      expect('}');
    } else if (c == '[') {
      ++i_;
      v.type = Value::Array;
      if (eat(']')) return v;
      do v.items.push_back(value());
      while (eat(','));
      expect(']');
    } else if (c == '"') {
      v.type = Value::String;
      v.str = string();
    } else if (word("true")) {
      v.type = Value::Bool;
      v.b = true;
    } else if (word("false")) {
      v.type = Value::Bool;
    } else if (word("null")) {
      v.type = Value::Null;
    } else {
      const char* start = s_.c_str() + i_;
      char* end = nullptr;
      v.num = std::strtod(start, &end);
      if (end == start) fail("bad value");
      i_ += (size_t)(end - start);
      v.type = Value::Number;
    }
    return v;
  }

  std::string string() {
    if (i_ >= s_.size() || s_[i_] != '"') fail("expected string");
    ++i_;
    std::string out;
    while (i_ < s_.size() && s_[i_] != '"') {
      char c = s_[i_++];
      if (c == '\\' && i_ < s_.size()) {
        char e = s_[i_++];
        switch (e) {
          case 'n': out += '\n'; break;
          case 't': out += '\t'; break;
          case 'u': i_ += 4; out += '?'; break;  // not needed for scenarios
          default: out += e;
        }
      } else {
        out += c;
      }
    }
    if (i_ >= s_.size()) fail("unterminated string");
    ++i_;
    return out;
  }

  const std::string& s_;
  size_t i_ = 0;
};

inline Value parse(const std::string& text) { return Parser(text).parse(); }

}  // namespace json
