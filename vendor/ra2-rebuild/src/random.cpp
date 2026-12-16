#include "random.h"


int Random3Class::Mix1[TABLE_SIZE] = {
	0x0baa96887, 0x01e17d32c, 0x003bcdc3c, 0x00f33d1b2,
	0x076a6491d, 0x0c570d85d, 0x0e382b1e3, 0x078db4362,
	0x07439a9d4, 0x09cea8ac5, 0x089537c5c, 0x02588f55d,
	0x0415b5e1d, 0x0216e3d95, 0x085c662e7, 0x05e8ab368,
	0x03ea5cc8c, 0x0d26a0f74, 0x0f3a9222b, 0x048aad7e4
};

int Random3Class::Mix2[TABLE_SIZE] = {
	0x04b0f3b58, 0x0e874f0c3, 0x06955c5a6, 0x055a7ca46,
	0x04d9a9d86, 0x0fe28a195, 0x0b1ca7865, 0x06b235751,
	0x09a997a61, 0x0aa6e95c8, 0x0aaa98ee1, 0x05af9154c,
	0x0fc8e2263, 0x0390f5e8c, 0x058ffd802, 0x0ac0a5eba,
	0x0ac4874f6, 0x0a9df0913, 0x086be4c74, 0x0ed2c123b
};

RandomClass::RandomClass(unsigned seed) : Seed(seed)
{
}

int RandomClass::operator()()
{
	Seed = Seed * MULT_CONSTANT + ADD_CONSTANT;
	return (Seed >> THROW_AWAY_BITS) & ((1 << SIGNIFICANT_BITS) - 1);
}

int RandomClass::operator()(int minval, int maxval)
{
	return Pick_Random_Number(*this, minval, maxval);
}

Random2Class::Random2Class(unsigned seed) : Index1(0), Index2(103)
{
	Random3Class generator(seed);
	for (int i = 0; i < TABLE_SIZE; ++i) {
		Table[i] = generator();
	}
	IsLocked = false;
}

int Random2Class::operator()()
{
	if (IsLocked) return 0;
	Table[Index1] ^= Table[Index2];
	int value = Table[Index1];
	++Index1;
	++Index2;
	if (Index1 >= TABLE_SIZE) Index1 = 0;
	if (Index2 >= TABLE_SIZE) Index2 = 0;
	return value;
}

int Random2Class::operator()(int minval, int maxval)
{
	return Pick_Random_Number(*this, minval, maxval);
}

Random3Class::Random3Class(unsigned seed1, unsigned seed2) : Seed(seed1), Index(seed2)
{
}

int Random3Class::operator()()
{
	int left = Seed;
	int right = Index++;
	for (int round = 0; round < 4; ++round) {
		int saved = right;
		int mixed = Mix1[round] ^ right;
		int low = mixed & 0xffff;
		int high = mixed >> 16;
		int square = ~(high * high) + low * low;
		right = (((square >> 16 | square << 16) ^ Mix2[round]) + high * low) ^ left;
		left = saved;
	}
	return right;
}

int Random3Class::operator()(int minval, int maxval)
{
	return Pick_Random_Number(*this, minval, maxval);
}
