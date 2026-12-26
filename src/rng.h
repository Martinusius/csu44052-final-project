#ifndef _RNG_H_
#define _RNG_H_

#include <random>

struct Range {
	float min, max;
};

struct Rng {
	std::minstd_rand engine;

	Rng(int x, int z) {
		std::seed_seq seed{ x, z };
		engine.seed(seed);
	}

	float range(float min, float max) {
		return std::uniform_real_distribution<float>(min, max)(engine);
	}

	float range(Range r) {
		return range(r.min, r.max);
	}

	bool chance(float probability) {
		return range(0.0f, 1.0f) < probability;
	}
};

#endif
