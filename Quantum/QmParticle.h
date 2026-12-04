#ifndef QMPARTICLE_H
#define QMPARTICLE_H

#include <glm/glm.hpp>
#include "QmBody.h"

namespace Quantum {
	class QmUpdater;

	class QmParticle : public QmBody {
	public:
		QmParticle();
		QmParticle(glm::vec3, glm::vec3, glm::vec3, float mass = 1.0f);
		~QmParticle();
		virtual void integrate(float);

		void addForce(glm::vec3 f);
		void reset();

		glm::vec3 getAcc();
		glm::vec3 getVel();
		glm::vec3 getPos();
		float getInvMass();
		float getQ();
		void setAcc(glm::vec3 acc);
		void setDamping(float d) { damping = d; }
		float getDamping() const { return damping; }

		void setUpdater(QmUpdater* updater);
		QmUpdater* getUpdater();

	private:
		QmUpdater* updater;
		glm::vec3 position;
		glm::vec3 velocity;
		glm::vec3 acceleration;
		glm::vec3 forceAccumulator;
		float invMass;
		float damping;
		float q;
	};
}

#endif