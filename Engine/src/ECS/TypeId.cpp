#include "TypeId.h"


uint32_t NextTypeRegistryGeneration() {
	static uint32_t generation = 0;

	return ++generation;
}