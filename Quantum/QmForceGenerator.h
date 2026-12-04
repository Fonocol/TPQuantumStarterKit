#ifndef QMFORCEGENERATOR_H
#define QMFORCEGENERATOR_H

#include <glm/glm.hpp>
#include "QmParticle.h"

namespace Quantum {

	class QmForceGenerator {
	public:
		bool enabled = true;
		virtual ~QmForceGenerator() {}
		virtual void update(QmParticle* p) = 0;
	};

	class QmDrag : public QmForceGenerator {
	public:
		QmDrag(float k1, float k2);
		void update(QmParticle* p) override;
	private:
		float k1;
		float k2;
	};

	class QmMagnetism : public QmForceGenerator {
	public:
		QmMagnetism(float k, glm::vec3* cursor, float FIXEDCHARGE, float epsilon = 0.5f);
		void update(QmParticle* p) override;
	private:
		float k;
		glm::vec3* cursor;
		float FIXEDCHARGE;
		float epsilon;
	};

	class QmSpring : public QmForceGenerator {
	public:
		QmSpring(QmParticle* otherParticle, float k, float RESTLENGTH);
		void update(QmParticle* p) override;

	private:
		QmParticle* otherParticle;
		float k;
		float RESTLENGTH;
	};

	class QmForceRegistry {
	public:
		QmForceRegistry(QmParticle* p, QmForceGenerator* fg) : p(p), fg(fg) {}
		QmParticle* p;
		QmForceGenerator* fg;
	};

	
	
}

#endif