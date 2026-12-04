#include "stdafx.h"
#include "QmParticle.h"
#include "QmUpdater.h"

using namespace Quantum;

QmParticle::QmParticle() : position(0, 0, 0), velocity(0, 0, 0), acceleration(0, 0, 0), forceAccumulator(0, 0, 0), invMass(1.0f), damping(0.999f),q(-3.2f), updater(nullptr)
{
	type = TYPE_PARTICLE;
}

QmParticle::QmParticle(glm::vec3 pos, glm::vec3 vel, glm::vec3 acc, float mass) : QmParticle()
{
	position = pos;
	velocity = vel;
	acceleration = acc;
	invMass = (mass > 0.0f) ? (1.0f / mass) : 0.0f;
}

QmParticle::~QmParticle()
{
	delete updater;
}

void QmParticle::addForce(glm::vec3 f)
{
	forceAccumulator += f;
}

void QmParticle::reset()
{
	acceleration = glm::vec3(0, 0, 0);

	forceAccumulator = glm::vec3(0, 0, 0);
}

void QmParticle::integrate(float t)
{
	if (invMass <= 0.0f) return;

	acceleration += forceAccumulator * invMass;
	position += velocity * t;
	velocity += acceleration * t;
	velocity *= damping;

	if (updater)
		updater->update(position);
}

glm::vec3 QmParticle::getAcc() { return acceleration; }
glm::vec3 QmParticle::getVel() { return velocity; }
glm::vec3 QmParticle::getPos() { return position; }
float QmParticle::getInvMass() { return invMass; }
float QmParticle::getQ() { return q; }
void QmParticle::setAcc(glm::vec3 acc) { acceleration = acc; }

void QmParticle::setUpdater(QmUpdater* updater)
{
	this->updater = updater;
}

QmUpdater* QmParticle::getUpdater()
{
	return updater;
}