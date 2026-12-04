#ifndef QMWORLD_H
#define QMWORLD_H

#include <vector>
#include <glm/glm.hpp>
#include "QmForceGenerator.h"

namespace Quantum {

	class QmBody;

	class QmWorld {
	public:
		QmWorld();
		~QmWorld();
		void simulate(float);
		void addBody(QmBody*);
		void addForceRegistry(QmForceRegistry*);
		std::vector<QmBody*> getBodies();
		std::vector<QmForceRegistry*> getForceRegistries();
		void setGravity(glm::vec3 g);
		glm::vec3 getGravity();
		void clear();

		// Paramètres Frame Rate Independence
		bool useDELTA = true;
		float DELTA = 0.01f; // Pas fixe de 10 ms (100 ticks/sec)

	private:
		float time;
		float ticktime;
		glm::vec3 gravity;
		std::vector<QmBody*> bodies;
		std::vector<QmForceRegistry*> forceRegistries;

		float tick(float t);
		void interpolate(float dt);
		void resetBodies();
		void applyGravity();
		void updateForces();
		void integrate(float);
	};
}

#endif