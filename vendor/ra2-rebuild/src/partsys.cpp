/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#define INCLUDE_COM
#include "always.h"
#include "geometry.h" // RA2: the header statics, in the order of the unit's initializer table
#include "rect.h"

#include "partsys.h"

#include "_map.h"
#include "_rtti.h"
#include "ccrand.h"
#include "cell.h"
#include "foot.h"
#include "ftimer.h" // RA2: Fire_AI reads Frame; moved from the appended tail to its alphabetical place: archive convention, no reference lists it for this unit, the image cannot confirm
#include "globals.h"
#include "goptions.h"
#include "inline.h"
#include "laser.h"
#include "matrix3d.h"
#include "ovrlight.h"
#include "particle.h"
#include "psystype.h"
#include "ptype.h"
#include "scenario.h"
#include "sun.h"
#include "swizzle.h"
#include "techno.h"
#include "tracker.h"
#include "vector.h"
#include "wave.h"






/// <summary>
/// RA2
/// </summary>
static inline void _Add_System(ParticleSystemClass * system) // RA2: systems are added through this helper
{
	ParticleSystems.Add(system);
}


/// <summary>
/// RA2
/// </summary>
static inline Vector3 Normalize_Direction(const Vector3 & vec) // RA2: the executable normalizes through an inline layer of its own
{
	float len = (float)fastmath::sqrt(vec.Z * vec.Z + vec.Y * vec.Y + vec.X * vec.X);
	if (len != 0.0) {
		return(vec / len);
	}
	return(vec);
}


/// <summary>
/// Creates a particle system of the specified type.
/// This routine adds the new system to the global particle system list and places
/// it on the map. The system aims its particles at the target object, or at the
/// spawn coordinate when no target was given. A system given a source object rides
/// along with it and inherits whatever that source is currently shooting at.
/// </summary>
/// <param name="target">The object the system should aim at, if any.</param>
/// <param name="source">The object the system is attached to, if any.</param>
/// <param name="spawn_coord">The coordinate to aim at when no target object was given.</param>
ParticleSystemClass::ParticleSystemClass(ParticleSystemTypeClass const * type, Coord const & coord, AbstractClass * target, AbstractClass * source, Coord const & spawn_coord) :
	BASECLASS(),
	Class((ParticleSystemTypeClass *)type),
	CoordOffset(0, 0, 0),
	SystemParticles(),
	SpawnCoord(COORD_NONE),
	Source(NULL),
	Target(NULL),
	SpawnFrames(Class->SpawnFrames),
	Lifetime(Class->Lifetime),
	SparkSpawnFrames(Class->SparkSpawnFrames),
	SparkRadius(29),
	IsMarkedForDeletion(false),
	IsRandomSparkDirection(false)
{
	Create_ID();
	ParticleSystems.Add(this);

	SystemParticles.Clear();

	if (target != NULL) {
		SpawnCoord = target->Center_Coord();
		if (Map[target->Center_Coord()].IsUnderBridge && target->RTTI == RTTI_CELL) {
			SpawnCoord.Z += BRIDGE_LEPTON_HEIGHT;
		}
	} else {
		SpawnCoord = spawn_coord;
	}

	Coord spawn;
	spawn.X = coord.X;
	spawn.Y = coord.Y;
	spawn.Z = coord.Z;

	if (source != NULL) {
		Source = source;
		TechnoClass * techno = Dynamic_Cast<TechnoClass *>(source);
		if (techno != NULL) {
			Target = techno->TarCom;
		}
	} else {
		Source = NULL;
		Target = target;
	}

	Unlimbo(spawn);

	if (Source != NULL) {
		CoordOffset = Coord(Position) - Source->Center_Coord();
	}

	ObjectPtrTracker.Add(this);
}


/// <summary>
/// Creates a particle system with no type attached.
/// The system adds itself to the global particle system list, but it has no type
/// to take its behavior from until one is assigned to it.
/// </summary>
ParticleSystemClass::ParticleSystemClass(void) :
	BASECLASS(),
	Class(NULL),
	SystemParticles(),
	SpawnCoord(COORD_NONE),
	Source(NULL),
	Target(NULL),
	SpawnFrames(0),
	Lifetime(0),
	SparkSpawnFrames(0),
	SparkRadius(0),
	IsMarkedForDeletion(false),
	IsRandomSparkDirection(false)
{
	SystemParticles.Clear();
	ParticleSystems.Add(this);
	ObjectPtrTracker.Add(this);
}


/// <summary>
/// Destroys this particle system.
/// Every particle the system is still holding dies along with it, and the system
/// removes itself from the global tracking lists.
/// </summary>
ParticleSystemClass::~ParticleSystemClass(void)
{
	Detach_This_From_All(this);
	Limbo();

	while (SystemParticles.Count()) {
		delete SystemParticles[0];
		ObjectsToDelete.Delete(SystemParticles[0]);
		SystemParticles.Delete(SystemParticles[0]);
	}

	Class = NULL;

	ParticleSystems.Delete(this);
	AbstractTypePtrTracker.Delete(this);
	ObjectPtrTracker.Delete(this);
}


/// <summary>
/// Draws the momentary light this particle system casts.
/// The particles themselves are rendered by the layer they belong to; only systems
/// whose type calls for a one frame light draw anything here. The light waxes and
/// wanes with how full of particles the system currently is.
/// </summary>
void ParticleSystemClass::Draw_It(Point2D const & point, Rect const & cliprect) const
{
	if (Class->OneFrameLight) {
		if (Class->LightSize > 0 && SystemParticles.Count() > 0) {
			float cap = (float)SystemParticles.Count() / (float)Class->ParticleCap;
			float fullness = MAX(0.4, MIN(1, cap));
			int spotsize = (int)(fullness * Class->LightSize);
			SpotLightClass * spotlight = new SpotLightClass(PositionCoord, spotsize);
			spotlight->Set_Radius(SparkRadius);
			spotlight->Draw_It();
			delete spotlight;
		}
	}
}


/// <summary>
/// Creates one of the particles this system is built to hold.
/// The kind of particle comes from this system's own type, so a system that holds
/// nothing will quietly create nothing.
/// </summary>
/// <param name="coord1">The coordinate to create the particle at.</param>
/// <param name="coord2">The coordinate the particle should head toward.</param>
/// <returns>Returns with a pointer to the particle created. Otherwise, NULL is returned.</returns>
ParticleClass * ParticleSystemClass::Spawn_Held_Particle(Coord const & coord1, Coord const & coord2)
{
	if (Class->HoldsWhat == PARTICLE_NONE) {
		return(NULL);
	}

	ParticleClass * particle = new ParticleClass(ParticleTypes[Class->HoldsWhat], coord1, coord2, this);
	if (particle != NULL) {
		SystemParticles.Add(particle);
		return(particle);
	}
	return(NULL);
}


/// <summary>
/// Creates a particle of the specified type within this system.
/// Unlike the held particle routines, the kind of particle is dictated by the
/// caller rather than by this system's own type.
/// </summary>
/// <returns>Returns with a pointer to the particle created. Otherwise, NULL is returned.</returns>
ParticleClass * ParticleSystemClass::Spawn_Particle(ParticleTypeClass * type, Coord const & coord)
{
	ParticleClass * particle = new ParticleClass(type, coord, COORD_NONE, 0);
	if (particle != 0) {
		SystemParticles.Add(particle);
		return particle;
	}
	return 0;
}



/// <summary>
/// Creates a held particle and slips it in at a random place in the system.
/// This routine is used where the draw order of the newest particles should vary,
/// so that a stream does not always paint its freshest particle on top of the
/// others.
/// </summary>
/// <param name="coord1">The coordinate to create the particle at.</param>
/// <param name="coord2">The coordinate the particle should head toward.</param>
/// <param name="v">How many of the trailing particles the new one may be shuffled among.</param>
/// <returns>Returns with a pointer to the particle created. Otherwise, NULL is returned.</returns>
ParticleClass * ParticleSystemClass::Spawn_Held_Particle_Random(Coord const & coord1, Coord const & coord2, int v)
{
	if (Class->HoldsWhat == PARTICLE_NONE) {
		return(NULL);
	}

	ParticleClass * particle = new ParticleClass(ParticleTypes[Class->HoldsWhat], coord1, coord2, this);
	if (particle == NULL || v <= 0) {
		return(NULL);
	}

	SystemParticles.Add(particle);

	int active_count = SystemParticles.Count();
	ParticleClass **vector = &SystemParticles[0];

	int random_range = v; // RA2: the smaller of active_count and v, worked out by hand
	if (active_count < random_range) { // RA2: the smaller of active_count and v, worked out by hand
		random_range = active_count; // RA2: the smaller of active_count and v, worked out by hand
	}
	int random_offset = abs(Scen->RandomNumber()) % random_range; // RA2: RandomNumber is called

	int source_index = active_count - 2;
	int stop_index = active_count - random_offset - 2;
	int insert_position = active_count - random_offset;

	if (source_index > stop_index) {
		ParticleClass **source = &vector[source_index];
		int move_count = source_index - stop_index;
		do {
			source[1] = *source;
			source--;
		} while (--move_count != 0);
	}
	vector[insert_position - 1] = particle;
	return(particle);
}


/// <summary>
/// Removes the specified particle from this system.
/// </summary>
/// <param name="index">Index of the particle to be removed.</param>
/// <returns>bool; Was there a particle at that index to remove?</returns>
bool ParticleSystemClass::Delete_Particle(int index)
{
	if (index < SystemParticles.Count()) {
		SystemParticles[index]->Delete_Me();
		SystemParticles.Delete(SystemParticles[index]);
		return(true);
	}
	return(false);
}


/// <summary>
/// Removes every particle this system is holding.
/// </summary>
void ParticleSystemClass::Clear_System(void)
{
	for (int i = SystemParticles.Count() - 1; i >= 0; i--) {
		Delete_Particle(i);
	}
}


/// <summary>
/// Handles the per-frame logic for a gas particle system.
/// This routine drifts the system's particles along and, as each one expires,
/// spawns the successor particle its type calls for, so that the cloud can change
/// character as it ages.
/// </summary>
void ParticleSystemClass::Gas_AI(void)
{
	int index; // RA2: one counter for both loops

	for (index = SystemParticles.Count() - 1; index >= 0; index--) {
		SystemParticles[index]->Behavior_AI();
	}

	for (index = SystemParticles.Count() - 1; index >= 0; index--) {
		ParticleClass * particle = SystemParticles[index];
		if (particle->IsToDie) {
			ParticleTypeClass const *type = particle->Class; // RA2: the class kept in a local
			if (type->NextParticle != PARTICLE_NONE) {
				Coord position = particle->PositionCoord; // RA2: the position copied by value
				ParticleTypeClass * next = ParticleTypes[type->NextParticle];
				Coord coord = position + type->NextParticleOffset;
				ParticleClass *spawned = new ParticleClass(next, coord, COORD_NONE, NULL); // RA2: no owning system is passed
				if (spawned != NULL) {
					SystemParticles.Add(spawned);
					spawned->Speed = particle->Speed;
					spawned->GasDrift = particle->GasDrift;
				}
			}
			particle->Delete_Me();
		} else {
			particle->Motion_AI();
		}
	}
}





/// <summary>
/// Handles the per-frame logic for a spark particle system.
/// While the system has spark frames left it throws out bursts of particles, each flung
/// along a randomly perturbed direction, either the type's spawn direction or one picked at
/// random for the burst. A light is cast on the first spark frame, and the spark radius
/// wanders from frame to frame so the shower appears to flicker. The system retires once the
/// spark frames run out.
/// </summary>
void ParticleSystemClass::Spark_AI(void)
{
	int index; // RA2: the loop counter is declared first
	if (SparkSpawnFrames > 0) {

		if (SparkSpawnFrames == 1 || Random_Double(0.0, 1.0) <= Class->SpawnSparkPercentage) {

			int random = Scen->RandomNumber;
			int count = Class->ParticleCap / 2 + abs(random) % (Class->ParticleCap / 2);

			ParticleTypeClass * held = ParticleTypes[Class->HoldsWhat];

			Random2Class & generator = Scen->RandomNumber; // RA2: the generator kept by reference
			int rand_y = generator;
			int rand_x = Scen->RandomNumber;

			Vector3 spark;
			float vertical_velocity = (float)(int(generator) % held->ZVelocityRange);
			spark.X = (float)(rand_x % held->XVelocity);
			spark.Y = (float)(rand_y % held->YVelocity);
			spark.Z = vertical_velocity;

			while (count > 0) {
				ParticleClass * particle = Spawn_Held_Particle(PositionCoord, PositionCoord);

				ParticleTypeClass const * ptype = particle->Class;
				Vector3 & dir = particle->MovementDirection;

				particle->MovementDirection.X = (float)(int(Scen->RandomNumber) % ptype->XVelocity);
				particle->MovementDirection.Y = (float)(int(Scen->RandomNumber) % ptype->YVelocity);
				particle->MovementDirection.Z = (float)(ptype->MinZVelocity + abs(int(Scen->RandomNumber)) % ptype->ZVelocityRange);

				float speed = (float)dir.Length();
				if (IsRandomSparkDirection) {
					particle->MovementDirection = spark + particle->MovementDirection;
				} else {
					Vector3 & spawndir = (Vector3 &)Class->SpawnDirection;
					particle->MovementDirection = spawndir + dir; // RA2: the direction reference is used
				}
				particle->MovementDirection = Normalize_Direction(particle->MovementDirection); // RA2: the local inline normalizer
				particle->MovementDirection = speed * particle->MovementDirection;

				count--;
			}

			if (Options.DetailLevel == 2) {
				if (SparkSpawnFrames == Class->SparkSpawnFrames && Class->LightSize > 0 && !Class->OneFrameLight) {
					new SpotLightClass(PositionCoord, Class->LightSize);
				}
			}
		}

		SparkSpawnFrames--;
		if (SparkSpawnFrames <= 0) {
			IsMarkedForDeletion = true;
		}

		double chance = Random_Double(0.0, 1.0);
		if (chance < 0.3) {
			int radius;
			if (SparkRadius - 3 <= 17) { // RA2: the clamp tested on the expression
				radius = 17;
			} else {
				radius = SparkRadius - 3;
			}
			SparkRadius = radius;
		} else if (chance < 0.6) {
			int radius = SparkRadius + 3;
			if (radius >= 41) {
				radius = 41;
			}
			SparkRadius = radius;
		}
	}

	for (index = 0; index < SystemParticles.Count(); index++) {
		SystemParticles[index]->Behavior_AI();
	}

	for (index = SystemParticles.Count() - 1; index >= 0; index--) {
		ParticleClass * particle = SystemParticles[index];
		if (particle->IsToDie) {
			particle->Delete_Me();
		}
	}
}





#include "cast.h"

static inline bool Is_Object(AbstractClass const * a)
{
	if (a == NULL) return(false);
	unsigned char flag = (a->AbstractFlags >> 1) & 1;
	return(flag != 0);
}


/// <summary>
/// Handles the per-frame logic for a smoke particle system.
/// The system rides along with whatever it is attached to, unless that is a building, ages
/// its particles, and replaces each expiring one with a pair of successors thrown out to
/// either side, so that the column spreads as it rises. Fresh particles are emitted on the
/// spawn interval, which lengthens as the system tires until it finally retires.
/// </summary>
void ParticleSystemClass::Smoke_AI(void)
{
	int i;

	if (Is_Object(Source) && Source->What_Am_I() != RTTI_BUILDING) {
		Set_Coord(Source->Center_Coord() + CoordOffset);
	}

	for (i = 0; i < SystemParticles.Count(); i++) {
		SystemParticles[i]->Behavior_AI();
	}

	for (i = SystemParticles.Count() - 1; i >= 0; i--) {
		ParticleClass *spart = SystemParticles[i];
		if (spart->IsToDie) {
			if (spart->Class->NextParticle != PARTICLE_NONE) {
				Coord coord = spart->Get_Coord();
				int xrand = Scen->RandomNumber % (spart->Class->Radius >> 3);
				if (xrand <= 0) {
					xrand = xrand - (spart->Class->Radius >> 3);
				} else {
					xrand = (spart->Class->Radius >> 3) + xrand;
				}
				int yrand = Scen->RandomNumber % (spart->Class->Radius >> 3);
				if (yrand <= 0) {
					yrand = yrand - (spart->Class->Radius >> 3);
				} else {
					yrand = (spart->Class->Radius >> 3) + yrand;
				}
				ParticleTypeClass * next = ParticleTypes[spart->Class->NextParticle];
				Point2D offset(xrand, yrand);
				ParticleClass * npart = Spawn_Particle(next, coord + offset);
				if (npart != NULL) {
					npart->Speed = spart->Speed;
					npart->Translucency = spart->Translucency + (Scen->RandomNumber % 6 != 0 ? 25 : 0);
				}
				ParticleClass * ppart = Spawn_Particle(next, coord - offset);
				if (ppart != NULL) {
					ppart->Speed = spart->Speed;
					ppart->Translucency = spart->Translucency + (Scen->RandomNumber % 6 != 0 ? 25 : 0);
				}
			}
			spart->Delete_Me();
		} else {
			spart->Motion_AI();
		}
	}

	if (!IsMarkedForDeletion && IsActive && (Frame % (int)SpawnFrames) == 0) {
		FootClass * foot = As_Foot(Source);
		if (foot == NULL || foot->CurrentTube < 0) {
			Coord scoord = Get_Coord() + Coord(Scen->RandomNumber % (Class->SpawnRadius + 1), Scen->RandomNumber % (Class->SpawnRadius + 1), 10);
			if (Class->HoldsWhat != PARTICLE_NONE) {
				ParticleClass *npart = new ParticleClass(ParticleTypes[Class->HoldsWhat], scoord, SpawnCoord, this);
				if (npart != NULL) {
					SystemParticles.Add(npart);
					if (SpawnFrames > Class->SpawnTranslucencyCutoff) {
						npart->Translucency += 25;
					}
					npart->Speed = npart->Speed - (SpawnFrames - Class->SpawnFrames) * 0.35f;
					if (npart->Speed < 2.0) {
						npart->Speed = 2.0f;
					}
				}
			}
		}
	}

	SpawnFrames = Class->Slowdown + SpawnFrames;
	if (SpawnFrames > Class->SpawnCutoff) {
		IsMarkedForDeletion = true;
	}
}





/// <summary>
/// Handles the per-frame logic for a railgun particle system.
/// The first pass lays a spiral of particles along the line from the firer to the
/// target, jittering each one so that the trail looks ragged, and draws the
/// accompanying laser beam if the type calls for one. After that the system merely
/// ages its particles until the last of them has faded.
/// </summary>
void ParticleSystemClass::Railgun_AI(void)
{
	int i;
	if (!IsMarkedForDeletion && SystemParticles.Count() == 0) {
		Point3D delta = SpawnCoord - Get_Coord();
		int dx = delta.X;
		int dy = delta.Y;
		int dz = delta.Z;
		int total_dist = (int)fastmath::sqrt(
			(double)dx * (double)dx +
			(double)dy * (double)dy +
			(double)dz * (double)dz);

		double dy_double = dy;
		double dx_double = dx;
		double horiz = dy_double * dy_double;
		int horiz_dist = (int)fastmath::sqrt(horiz + dx_double * dx_double);

		int clamped_z = dz;
		int clamped_x = dx;
		if (clamped_z >= total_dist) clamped_z = total_dist;
		if (clamped_z <= -total_dist) clamped_z = -total_dist;
		if (clamped_x >= horiz_dist) clamped_x = horiz_dist;
		if (clamped_x <= -horiz_dist) clamped_x = -horiz_dist;

		int num_particles = (int)((double)total_dist * Class->ParticlesPerCoord);
		float dist_f = (float)total_dist;
		float elevation = fastmath::asin((double)clamped_z / dist_f);
		float azimuth = fastmath::acos((double)clamped_x / horiz_dist);
		if (dy < 0) azimuth = -azimuth;

		Matrix3D mat;
		mat.Make_Identity();
		mat.Rotate_Z(azimuth);
		mat.Rotate_X(elevation);

		float velocity_accum = 0.0f;
		i = 0;
		if (num_particles > 0) {
			float num_particles_f = (float)num_particles;
			do {
				float frac = (float)i / num_particles_f;
				double angle = dist_f;
				angle *= frac;
				angle *= Class->SpiralDeltaPerCoord;
				double sine = fastmath::sin(angle);
				double cosine = fastmath::cos(angle);

				Vector3 spiral(0.0f, cosine, sine);
				spiral = mat * spiral;
				Vector3 scaled = (float)Class->SpiralRadius * spiral;

				Vector3 tmp(
					((Random_Pick(0, 0x7ffffffe) * 4.656612877414201e-10) - 0.5)
						* Class->PositionPerturbationCoefficient,
					((Random_Pick(0, 0x7ffffffe) * 4.656612877414201e-10) - 0.5)
						* Class->PositionPerturbationCoefficient,
					((Random_Pick(0, 0x7ffffffe) * 4.656612877414201e-10) - 0.5)
						* Class->PositionPerturbationCoefficient);
				scaled += tmp;

				Coord particle_pos;
				particle_pos = Point3D((int)scaled.X, (int)scaled.Y, (int)scaled.Z)
					+ Lerp(Get_Coord(), SpawnCoord, frac);
				ParticleClass * particle =
					Spawn_Held_Particle(particle_pos, particle_pos);

				particle->MovementDirection = spiral;
				Vector3 move(
					((Random_Pick(0, 0x7ffffffe) * 4.656612877414201e-10) - 0.5)
						* Class->MovementPerturbationCoefficient,
					((Random_Pick(0, 0x7ffffffe) * 4.656612877414201e-10) - 0.5)
						* Class->MovementPerturbationCoefficient,
					((Random_Pick(0, 0x7ffffffe) * 4.656612877414201e-10) - 0.5)
						* Class->MovementPerturbationCoefficient);
				particle->MovementDirection += move;
				particle->MovementDirection =
					Normalize(particle->MovementDirection);

				float vp =
					((Random_Pick(0, 0x7ffffffe) * 4.656612877414201e-10)
						+ velocity_accum - 0.5)
					* (Class->VelocityPerturbationCoefficient * 0.5);

				velocity_accum = (float)MAX(MIN(vp, Class->VelocityPerturbationCoefficient),
					-Class->MovementPerturbationCoefficient);

				particle->Speed = velocity_accum + particle->Class->Velocity;
				i++;
			} while (i < num_particles);
		}

		if (Class->IsLaser) {
			new LaserDrawClass(
				Get_Coord(), SpawnCoord, 0, true, Class->LaserColor,
				RGBClass(0, 0, 0), RGBClass(0, 0, 0),
				10, false, true, 0.5f, 0.0f);
		}
		IsMarkedForDeletion = true;
	}

	for (i = 0; i < SystemParticles.Count(); i++) {
		SystemParticles[i]->Behavior_AI();
	}
	for (int j = SystemParticles.Count() - 1; j >= 0; j--) {
		ParticleClass * particle = SystemParticles[j];
		if (particle->IsToDie) particle->Delete_Me();
	}
}



/*
 * These are the unit-step tables used to nudge a fire particle's spawn point sideways,
 * indexed by facing in the order N, NE, E, SE, S, SW, W, NW. Only Fire_AI reads them.
 */
static int _FireStepX[FACING_COUNT] = { 1,  1,  0, -1, -1, -1,  0,  1 };
static int _FireStepY[FACING_COUNT] = { 0,  1,  1,  1,  0, -1, -1, -1 };


/// <summary>
/// Handles the per-frame logic for a fire stream particle system.
/// The stream follows the firer's aim while its turret is turning, and each fresh
/// particle is launched toward a point that swings in and out along the line of fire, so
/// that the jet appears to pulse.
/// </summary>
void ParticleSystemClass::Fire_AI(void)
{
	int i;

	for (i = SystemParticles.Count()-1; i >= 0; i--) {
		ParticleClass *spart = SystemParticles[i];
		spart->Behavior_AI();
		spart->Motion_AI();
	}

	for (i = SystemParticles.Count()-1; i >= 0; i--) {
		ParticleClass *spart = SystemParticles[i];
		if (spart->IsToDie) {
			spart->Delete_Me();
		}
	}

	bool reaimed = false;
	TechnoClass *source = Dynamic_Cast<TechnoClass *>(Source);
	if (source != NULL) {
		if (source->IsActive) {
			if (source->TarCom != NULL && source->PrimaryFacing.Is_Rotating()) {
				Coord cc = source->TarCom->Center_Coord();
				Coord delta = cc - source->Get_Coord();
				int dist = (int)fastmath::sqrt((double)delta.X * (double)delta.X + (double)delta.Y * (double)delta.Y + (double)delta.Z * (double)delta.Z);
				Coord aim = Move_Coord(source->Get_Coord(), source->PrimaryFacing.Current(), dist); // RA2: the aim point is built, then copied in
				SpawnCoord = aim;
				Set_Coord(source->Fire_Coord(0));
				reaimed = true;
			}
		}
		if (!source->IsActive) {
			Delete_Me();
		}
	} else {
		Delete_Me();
	}

	if (!IsMarkedForDeletion && (!(Frame % Class->SpawnFrames) || (!(Frame % 3) && reaimed))) {
		int index = Frame % 500;

		Coord delta = Get_Coord() - SpawnCoord; // RA2: the offset as one subtraction
		int distsq = delta.Dot_Product(delta);

		int divisor;
		if ((float)fastmath::sqrt((double)distsq) < 200.0f) {
			divisor = 3;
		} else {
			divisor = 1;
		}

		int offset = (int)((double)(12 * SineTable[index]) / ((float)divisor * 3.0f));

		FacingType face = Facing_Between_Points(Get_Coord(), SpawnCoord); // RA2: both points taken as Point2D

		Coord spread = Coord(_FireStepX[face] * offset, _FireStepY[face] * offset, 0); // RA2: the spread offset as a Coord
		Spawn_Held_Particle_Random(Get_Coord() + Coord(0, 0, 1), SpawnCoord + spread, 4); // RA2: the spread added to the aim point
	}
}



/// <summary>
/// Handles the per-frame logic for this particle system.
/// This routine hands the system over to the update handler for whatever behavior
/// its type calls for, ages the system, and retires it once its lifetime has run
/// out and the last of its particles is gone.
/// </summary>
void ParticleSystemClass::AI(void)
{
	switch (Class->BehavesLike) {
		case PSYS_BEHAVIOR_SMOKE:
			Smoke_AI();
			break;
		case PSYS_BEHAVIOR_GAS:
			Gas_AI();
			break;
		case PSYS_BEHAVIOR_FIRE:
			Fire_AI();
			break;
		case PSYS_BEHAVIOR_SPARK:
			Spark_AI();
			break;
		case PSYS_BEHAVIOR_RAILGUN:
			Railgun_AI();
			break;
	}

	Lifetime--;
	if (Lifetime == 0) {
		Delete_Me();
	}
	if (IsActive && (IsMarkedForDeletion && SystemParticles.Count() == 0)) {
		Limbo();
		IsActive = false;
		ObjectsToDelete.Add(this);
	}
}


/// <summary>
/// Has this particle system finished its work?
/// A system is spent once it has been marked for deletion and the last of the
/// particles it was holding has died off.
/// </summary>
/// <returns>bool; Is the particle system spent?</returns>
bool ParticleSystemClass::Is_Inactive(void) const
{
	return(IsMarkedForDeletion && SystemParticles.Count() == 0);
}


/// <summary>
/// Determines which display layer this system is rendered in.
/// </summary>
/// <returns>Returns with the layer that this object should be drawn in.</returns>
LayerType ParticleSystemClass::In_Which_Layer(void) const
{
	return(LAYER_GROUND);
}


/// <summary>
/// Removes any reference this particle system has to the specified object.
/// This routine is called when an object is about to disappear, so that nothing
/// is left pointing at it. Losing the source object the system was attached to
/// also marks the system itself for deletion.
/// </summary>
/// <param name="target">The object that is going away.</param>
/// <param name="all">Is the object going away for good, as opposed to merely cloaking?</param>
void ParticleSystemClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);
	SystemParticles.Delete((ParticleClass *)target);
	if (target == Class) {
		Class = NULL;
	}
	if (target == Target) {
		Target = NULL;
	}
	if (target == Source) {
		IsMarkedForDeletion = true;
		Source = NULL;
	}
}


/// <summary>
/// Loads this particle system from the data stream.
/// Every pointer read back is handed to the swizzle manager, which remaps it once
/// all of the objects in the save file have been reconstructed.
/// </summary>
/// <param name="stream">The stream to read this object's data from.</param>
/// <returns>Returns with S_OK if the object was read successfully.</returns>
HRESULT STDMETHODCALLTYPE ParticleSystemClass::Load(IStream * stream)
{
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		new (this) ParticleSystemClass(NoInitClass());

		Swizzle_Pointer(&Class);
		Swizzle_Pointer(&Target);
		Swizzle_Pointer(&Source);

		int count = 0;
		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}

		while (count--) {
			ULONG pcbRead;
			ParticleClass *pptr = NULL;
			result = stream->Read(&pptr, sizeof(pptr), &pcbRead);
			if (FAILED(result)) {
				return(result);
			}
			SystemParticles.Add(pptr);
		}

		for (int index = 0; index < SystemParticles.Count(); index++) {
			Swizzle_Pointer(&SystemParticles[index]);
		}

		result = S_OK;
	}
	return(result);
}


/// <summary>
/// Saves this particle system to the data stream.
/// The particles the system holds are written out as raw pointers; they are
/// remapped by the swizzle manager when the system is read back in.
/// </summary>
/// <param name="stream">The stream to write this object's data to.</param>
/// <param name="cleardirty">Should the object be marked as clean once written?</param>
/// <returns>Returns with S_OK if the object was written successfully.</returns>
HRESULT STDMETHODCALLTYPE ParticleSystemClass::Save(IStream * stream, BOOL cleardirty)
{
	HRESULT result = BASECLASS::Save(stream, cleardirty);
	if (SUCCEEDED(result)) {
		int count = SystemParticles.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}

		for (int index = 0; index < count; index++) {
			result = stream->Write(&SystemParticles[index], sizeof(SystemParticles[index]), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}
	}
	return(result);
}


/// <summary>
/// Adds this particle system's state to the running game checksum.
/// This routine is used by the multiplayer sync check to notice when two machines
/// have drifted out of step with each other.
/// </summary>
/// <param name="crc">The checksum engine to submit this object's data to.</param>
void ParticleSystemClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	for (int i = 0; i < SystemParticles.Count(); i++) {
		crc(SystemParticles[i]->Fetch_ID());
	}
	if (Source != NULL) {
		crc(Source->Fetch_ID());
	}
	if (Target != NULL) {
		crc(Target->Fetch_ID());
	}
	crc(SpawnFrames);
	crc(Lifetime);
}


/// <summary>
/// Fetches the class identifier for this object.
/// This routine is part of the persistence support. The save process records the
/// identifier so that the load process knows what kind of object to build.
/// </summary>
/// <param name="retval">Pointer to the class identifier to fill in.</param>
/// <returns>Returns with S_OK, or E_POINTER if no destination was supplied.</returns>
HRESULT STDMETHODCALLTYPE ParticleSystemClass::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_ParticleSystemClass;
	return(S_OK);
}


/// <summary>
/// Marks the particle system for deletion.
/// </summary>
void ParticleSystemClass::Delete_Me(void) // RA2: defined here, between GetClassID and Fetch_Object_Size (0x0060CFF0)
{
	IsMarkedForDeletion = true;
}


/// <summary>
/// Fetches the size of this object.
/// This routine is used by the save process to know how many bytes of this object
/// must be written out.
/// </summary>
/// <returns>Returns with the number of bytes this object occupies.</returns>
int ParticleSystemClass::Fetch_Object_Size(void) const // RA2: takes no argument
{
	return(sizeof(*this));
}


/// <summary>
/// Fetches the RTTI type of this object.
/// </summary>
/// <returns>Returns with RTTI_PARTICLESYSTEM.</returns>
RTTIType ParticleSystemClass::Fetch_RTTI(void) const
{
	return(RTTI_PARTICLESYSTEM);
}


/// <summary>
/// Fetches the type object this particle system was created from.
/// </summary>
/// <returns>Returns with a pointer to the particle system type class object.</returns>
ObjectTypeClass const * ParticleSystemClass::Class_Of(void) const
{
	return(Class);
}


/// <summary>
/// Handles the per-frame logic for a web particle system.
/// This routine drifts the system's particles along and, as each one expires,
/// spawns the successor particle its type calls for in its place.
/// </summary>
#ifdef RA2_NON_MATCHING // not exact: no row of the original matches it yet (unplaced)
void ParticleSystemClass::Web_AI(void) // RA2: RA2's AI never calls it; defined last
{
	int i;

	for (i = SystemParticles.Count()-1; i >= 0; i--) {
		SystemParticles[i]->Behavior_AI();
	}

	for (i = SystemParticles.Count()-1; i >= 0; i--) {
		ParticleClass *spart = SystemParticles[i];
		if (spart->IsToDie) {
			if (spart->Class->NextParticle != PARTICLE_NONE) {
				Coord coord = spart->PositionCoord;
				ParticleTypeClass *next = ParticleTypes[spart->Class->NextParticle];
				Coord ncoord = coord + spart->Class->NextParticleOffset;
				ParticleClass *npart = new ParticleClass(next, ncoord);
				if (npart != NULL) {
					SystemParticles.Add(npart);
					npart->Speed = spart->Speed;
					npart->GasDrift = spart->GasDrift;
				}
			}
			spart->Delete_Me();
		} else {
			spart->Motion_AI();
		}
	}
}
#endif

