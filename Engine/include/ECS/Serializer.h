#pragma once

#include <bit>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include <type_traits>
#include <cstring>

#include "raylib.h"


namespace ser {
	template<typename T>
	constexpr T swapToDisk(T v) {
		static_assert(std::is_unsigned_v<T>, "swap unsigned ints only");
		if constexpr (std::endian::native == std::endian::big || sizeof(T) == 1) return v;
		else if constexpr (sizeof(T) == 2) return static_cast<T>(__builtin_bswap16(v));
		else if constexpr (sizeof(T) == 4) return static_cast<T>(__builtin_bswap32(v));
		else return static_cast<T>(__builtin_bswap64(v));
	}

	constexpr uint32_t FourCC(char a, char b, char c, char d) {
		return (uint32_t(uint8_t(a)) << 24) | (uint32_t(uint8_t(b)) << 16) | (uint32_t(uint8_t(c)) << 8) | uint32_t(uint8_t(d));
	}
}

constexpr uint32_t SCENE_MAGIC = ser::FourCC('E', 'G', '7', 'S');
constexpr uint16_t SCENE_VER = 4;

struct AssetMap {
	std::vector<uint16_t> models, sprites, anims;
};
constexpr uint16_t INVALID_REF = 0xFFFF;

class Writer {
	public:
		void u8(uint8_t v) { raw(&v, 1); }
		void u16(uint16_t v) { v = ser::swapToDisk(v); raw(&v, 2); }
		void u32(uint32_t v) { v = ser::swapToDisk(v); raw(&v, 4); }
		void i32(int32_t v) { u32(std::bit_cast<uint32_t>(v)); }
		void f32(float v) { u32(std::bit_cast<uint32_t>(v)); }
		void b(bool v) { u8(v ? 1 : 0); }

		void str(const std::string& s) { u32(uint32_t(s.size())); raw(s.data(), s.size()); }

		void vec2(Vector2 v) { f32(v.x); f32(v.y); }
		void vec3(Vector3 v) { f32(v.x); f32(v.y); f32(v.z); }
		void color(Color c) { u8(c.r); u8(c.g); u8(c.b); u8(c.a); }

		void modelRef(uint16_t id) { u16(id); }
		void spriteRef(uint16_t id) { u16(id); }
		void animRef(uint16_t id) { u16(id); }

		// Size patching: reserve a u32, write the block, then patch the size in.
		size_t position() const { return mBuf.size(); }
		size_t reserveU32() { size_t at = mBuf.size(); u32(0); return at; }
		void patchU32(size_t at, uint32_t v) {
			v = ser::swapToDisk(v);
			std::memcpy(mBuf.data() + at, &v, 4);
		}

		const std::vector<uint8_t>& data() const { return mBuf; }

		bool saveToFile(const char* path) const {
			FILE* f = std::fopen(path, "wb");
			if (!f) return false;
			bool good = std::fwrite(mBuf.data(), 1, mBuf.size(), f) == mBuf.size();
			return std::fclose(f) == 0 && good;
		}

	private:
		void raw(const void* p, size_t n) {
			const uint8_t* b = static_cast<const uint8_t*>(p);
			mBuf.insert(mBuf.end(), b, b + n);
		}

		std::vector<uint8_t> mBuf;
};

class Reader {
	public:
		Reader() = default;
		explicit Reader(std::vector<uint8_t> data) : mBuf(std::move(data)) {}

		bool loadFile(const char* path) {
			mBuf.clear(); mPos = 0; mError = false;
			FILE* f = std::fopen(path, "rb");
			if (!f) { mError = true; return false; }
			std::fseek(f, 0, SEEK_END);
			long size = std::ftell(f);
			std::fseek(f, 0, SEEK_SET);
			if (size < 0) { std::fclose(f); mError = true; return false; }
			mBuf.resize(size_t(size));
			mError = std::fread(mBuf.data(), 1, mBuf.size(), f) != mBuf.size();
			std::fclose(f);
			return !mError;
		}

		bool ok() const { return !mError; }
		size_t position() const { return mPos; }
		size_t size() const { return mBuf.size(); }
		void seek(size_t pos) { if (pos > mBuf.size()) mError = true; else mPos = pos; }

		uint8_t  u8() { uint8_t v = 0;  raw(&v, 1); return v; }
		uint16_t u16() { uint16_t v = 0; raw(&v, 2); return ser::swapToDisk(v); }
		uint32_t u32() { uint32_t v = 0; raw(&v, 4); return ser::swapToDisk(v); }
		int32_t  i32() { return std::bit_cast<int32_t>(u32()); }
		float    f32() { return std::bit_cast<float>(u32()); }
		bool     b() { return u8() != 0; }

		std::string str(uint32_t maxLen = 4096) {
			uint32_t n = u32();
			if (n > maxLen) { mError = true; return {}; }   // corrupt length guard
			std::string s(n, '\0');
			raw(s.data(), n);
			return s;
		}

		Vector2 vec2() { Vector2 v; v.x = f32(); v.y = f32(); return v; }
		Vector3 vec3() { Vector3 v; v.x = f32(); v.y = f32(); v.z = f32(); return v; }
		Color   color() { Color c; c.r = u8(); c.g = u8(); c.b = u8(); c.a = u8(); return c; }

		const AssetMap* map = nullptr;

		uint16_t modelRef() { return mapRef(map ? &map->models : nullptr); }
		uint16_t spriteRef() { return mapRef(map ? &map->sprites : nullptr); }
		uint16_t animRef() { return mapRef(map ? &map->anims : nullptr); }

	private:
		void raw(void* p, size_t n) {
			if (mError || n == 0) return;
			if (n > mBuf.size() - mPos) { mError = true; return; }   // never read past the end
			std::memcpy(p, mBuf.data() + mPos, n);
			mPos += n;
		}

		uint16_t mapRef(const std::vector<uint16_t>* table) {
			uint16_t i = u16();
			if (!table || i == INVALID_REF) return i;
			if (i >= table->size()) { mError = true; return INVALID_REF; }
			return (*table)[i];
		}

		std::vector<uint8_t> mBuf;
		size_t mPos = 0;
		bool mError = false;
};