#include "stdafx.h"
#include "QmForceGenerator.h"

using namespace Quantum;

QmDrag::QmDrag(float k1, float k2) : k1(k1), k2(k2)
{
}

void QmDrag::update(QmParticle* p)
{
	glm::vec3 vel = p->getVel();
	float speed = glm::length(vel);
	if (speed > 0.0001f)
	{
		float coeff = -(k1 * speed + k2 * speed * speed);
		p->addForce(glm::normalize(vel) * coeff);
	}
}

QmMagnetism::QmMagnetism(float k, glm::vec3* cursor, float FIXEDCHARGE, float epsilon)
	: k(k), cursor(cursor), FIXEDCHARGE(FIXEDCHARGE), epsilon(epsilon)
{
}

void QmMagnetism::update(QmParticle* p)
{
	if (!cursor) return;

	glm::vec3 d = p->getPos() - (*cursor);
	float r = glm::length(d);

	if (r > 0.0001f)
	{
		float num = k * (p->getQ() * FIXEDCHARGE);
		float denom = (r * r) + epsilon;
		float coeff = num / denom;
		p->addForce(glm::normalize(d) * coeff);
	}
}


QmSpring::QmSpring(QmParticle* otherParticle, float k, float RESTLENGTH)
	: otherParticle(otherParticle), k(k), RESTLENGTH(RESTLENGTH)
{
}

void QmSpring::update(QmParticle* p)
{
	if (!otherParticle) return;

	glm::vec3 d = p->getPos() - otherParticle->getPos();
	float dist = glm::length(d);

	if (dist > 0.0001f)
	{
		float coeff = -(dist - RESTLENGTH) * k;
		p->addForce(glm::normalize(d) * coeff);
	}
}