#pragma once

#include <utility>
#include <type_traits>
#include <string>
#include "raylib.h"


template<int N> struct FieldTag {};
constexpr int ENGEN7_MAX_FIELDS = 32;


#define ENGEN7_REFLECT_BEGIN static constexpr int ReflectBase = __COUNTER__; template<class V, int I> void reflectField(V& v, FieldTag<I>) {}
#define PROPERTY(Type, Name) template<class V> void reflectField(V& v, FieldTag<__COUNTER__ - ReflectBase - 1>) { v(#Name, Name); } Type Name

template<class T, class V>
void reflect(V& v, T& c) {
	[&] <int... I>(std::integer_sequence<int, I...>) {
		(c.reflectField(v, FieldTag<I>{}), ...);
	}(std::make_integer_sequence<int, ENGEN7_MAX_FIELDS>{});
}


struct FieldVisitor {
	virtual ~FieldVisitor() = default;
	virtual void visit(const char*, float&) {}
	virtual void visit(const char*, int&) {}
	virtual void visit(const char*, bool&) {}
	virtual void visit(const char*, Vector2&) {}
	virtual void visit(const char*, Vector3&) {}
	virtual void visit(const char*, Rectangle&) {}
	virtual void visit(const char*, BoundingBox&) {}
	virtual void visit(const char*, Color&) {}
	virtual void visit(const char*, std::string&) {}
	virtual bool visitEnum(const char*, int&) { return false; }
	virtual void unknown(const char*) {}
};

struct FieldVisitorAdapter {
	FieldVisitor& out;
	template<class T>
	void operator()(const char* name, T& field) {
		if constexpr (std::is_enum_v<T>) {
			int i = (int)field;
			if (out.visitEnum(name, i)) field = (T)i;
		}
		else if constexpr (requires { out.visit(name, field); }) out.visit(name, field);
		else out.unknown(name);
	}
};

template<class T>
concept Reflectable = requires { T::ReflectBase; };