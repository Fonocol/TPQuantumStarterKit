#include "stdafx.h"
#include <iostream>

#include "QmWorld.h"
#include "QmParticle.h"

using namespace Quantum;

QmWorld::QmWorld()
{
	std::cout << "Starting QmWorld." << std::endl;
	time = 0.f;
	ticktime = 0.f;
	gravity = glm::vec3(0.f, 0.f, 0.f);
}

QmWorld::~QmWorld()
{
}

void QmWorld::simulate(float t)
{
	time += t;
	float dt = time - ticktime;

	if (useDELTA)
	{
		while (dt >= DELTA)
		{
			dt = tick(DELTA);
		}
		interpolate(dt);
	}
	else
	{
		tick(t);
		interpolate(0.f);
	}
}

float QmWorld::tick(float t)
{
	resetBodies();
	applyGravity();
	updateForces();
	integrate(t);
	ticktime += t;
	return time - ticktime;
}

void QmWorld::interpolate(float dt)
{
	for (QmBody* b : bodies)
	{
		if (b->getType() == TYPE_PARTICLE)
		{
			QmParticle* p = static_cast<QmParticle*>(b);
			if (p->getUpdater())
			{
				p->getUpdater()->update(p->getPos() + dt * p->getVel());
			}
		}
	}
}

void QmWorld::resetBodies()
{
	for (QmBody* b : bodies)
	{
		if (b->getType() == TYPE_PARTICLE)
			static_cast<QmParticle*>(b)->reset();
	}
}

void QmWorld::applyGravity()
{
	for (QmBody* b : bodies)
	{
		if (b->getType() == TYPE_PARTICLE)
		{
			QmParticle* p = static_cast<QmParticle*>(b);
			p->setAcc(p->getAcc() + gravity);
		}
	}
}

void QmWorld::updateForces()
{
	for (QmForceRegistry* fr : forceRegistries)
	{
		if (fr->fg && fr->fg->enabled)
			fr->fg->update(fr->p);
	}
}

void QmWorld::integrate(float t)
{
	for (QmBody* b : bodies)
		b->integrate(t);
}

void QmWorld::addBody(QmBody* b)
{
	bodies.push_back(b);
}

void QmWorld::addForceRegistry(QmForceRegistry* f)
{
	forceRegistries.push_back(f);
}

std::vector<QmBody*> QmWorld::getBodies()
{
	return bodies;
}

std::vector<QmForceRegistry*> QmWorld::getForceRegistries()
{
	return forceRegistries;
}

void QmWorld::setGravity(glm::vec3 g) { gravity = g; }
glm::vec3 QmWorld::getGravity() { return gravity; }

void QmWorld::clear()
{
	for (QmForceRegistry* fr : forceRegistries)
	{
		delete fr->fg;
		delete fr;
	}
	forceRegistries.clear();

	for (QmBody* b : bodies)
	{
		delete b;
	}
	bodies.clear();

	time = 0.f;
	ticktime = 0.f;
}