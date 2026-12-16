#pragma once

#include <array>
#include <cassert>
#include <concepts>
#include <cstdint>
#include <string>


using ComponentType = uint8_t;

using TypeKey = uint32_t;
constexpr uint8_t INVALID_TYPE_ID = 0xFF;

constexpr TypeKey HashTypeName(const char* s) {
	uint32_t h = 2166136261u;
	while (*s) {
		h ^= uint8_t(*s++);
		h *= 16777619u;
	}

	return h;
}


#define ENGEN7_TYPE(Name) static constexpr const char* TypeName = #Name; static constexpr TypeKey TypeHash = HashTypeName(#Name);
#define ENGEN7_COMPONENT(Name) ENGEN7_TYPE(Name) ENGEN7_REFLECT_BEGIN
#define ENGEN7_SYSTEM(Name) ENGEN7_TYPE(Name)


template <typename T>
concept NamedType = requires {
	{ T::TypeName } -> std::convertible_to<const char*>;
	{ T::TypeHash } -> std::convertible_to<TypeKey>;
};


uint32_t NextTypeRegistryGeneration();

template<uint8_t MaxTypes>
class TypeRegistry {
	public:
		TypeRegistry() : mGeneration(NextTypeRegistryGeneration()) {}

		template<NamedType T>
		uint8_t add() {
			assert(mCount < MaxTypes && "Too many types registered");
			assert(find(T::TypeHash) == INVALID_TYPE_ID && "Registered twice, or two names share a hash");
			uint8_t id = mCount++;
			mHashes[id] = T::TypeHash;
			mNames[id] = T::TypeName;
			mGeneration = NextTypeRegistryGeneration();

			return id;
		}

		template<NamedType T>
		uint8_t idOf() const {
			struct Cache {
				uint32_t generation = 0;
				uint8_t id = INVALID_TYPE_ID;
			};

			static Cache cache;
			if (cache.generation != mGeneration) {
				cache = { mGeneration, find(T::TypeHash) };
			}

			return cache.id;
		}

		uint8_t find(TypeKey hash) const {
			for (uint8_t i = 0; i < mCount; ++i) {
				if (mHashes[i] == hash) return i;
			}

			return INVALID_TYPE_ID;
		}

		uint8_t count() const { return mCount; }
		
		const std::string& name(uint8_t id) const { return mNames[id]; }

	private:
		std::array<TypeKey, MaxTypes> mHashes{};
		std::array<std::string, MaxTypes> mNames{};
		uint8_t mCount = 0;
		uint32_t mGeneration;
};