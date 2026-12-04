// Physics-engine.cpp : définit le point d'entrée pour l'application console.
//

#include "stdafx.h"
#include <Windows.h>
#include <stdio.h>
#include <gl/GLU.h>
#include <gl/GL.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <ctime>
#include <string>
#include <vector>

// Headers Dear ImGui
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl2.h"

#include "Quantum.h"
#include "GxWorld.h"
#include "GxParticle.h"
#include "GxUpdater.h"

using namespace std;
using namespace Quantum;

#define SCREEN_X 1280
#define SCREEN_Y 800
#define FPS_UPDATE 0.5
#define TITLE "Quantum Demo"

GxWorld gxWorld;
QmWorld pxWorld;

glm::vec3* mousePointer;

int scene = 0;
int VIEWPORT_X = 5; int VIEWPORT_Y = 5; int VIEWPORT_Z = 200;

GLuint DrawListSphere;

int buttons = 0;
float camRotate = 90.f;
float camDist = 30.f;
float camHeight = 0.f;
float mx = 0.f;
float my = 0.f;
bool paused = false;
float accTime = 0.0;
int fpsCount = 0;

float spawnTimer = 0.0f;
const float SPAWN_INTERVAL = 0.05f;

GLfloat light_pos[] = { 0.0, 6.0, 1.0, 1.0 };

struct SpringLink {
	QmParticle* p1;
	QmParticle* p2;
	bool isFixedPointer;
};

struct SimulationParams {
	bool gravityEnabled = false;
	float gravityY = -10.0f;

	bool dampingEnabled = true;
	float dampingValue = 0.995f;

	bool dragEnabled = true;
	bool magnetismEnabled = true;
	bool springsEnabled = true;

	float springK = 80.0f;
	float springRestLength = 2.5f;
} params;

std::vector<SpringLink> springLinks;
std::vector<QmParticle*> clickedCluster;

// ********************************************

void applyParamsToWorld()
{
	pxWorld.setGravity(params.gravityEnabled ? glm::vec3(0.f, params.gravityY, 0.f) : glm::vec3(0.f));

	float activeDamping = params.dampingEnabled ? params.dampingValue : 1.0f;
	for (QmBody* b : pxWorld.getBodies())
	{
		if (b->getType() == TYPE_PARTICLE)
		{
			static_cast<QmParticle*>(b)->setDamping(activeDamping);
		}
	}

	for (QmForceRegistry* fr : pxWorld.getForceRegistries())
	{
		if (dynamic_cast<QmDrag*>(fr->fg))
			fr->fg->enabled = params.dragEnabled;
		else if (dynamic_cast<QmMagnetism*>(fr->fg))
			fr->fg->enabled = params.magnetismEnabled;
		else if (dynamic_cast<QmSpring*>(fr->fg))
			fr->fg->enabled = params.springsEnabled;
	}
}


void drawSpring3D(glm::vec3 p1, glm::vec3 p2, int coils = 8, float radius = 0.12f)
{
	glm::vec3 dir = p2 - p1;
	float length = glm::length(dir);
	if (length < 0.001f) return;

	glm::vec3 u = dir / length;


	glm::vec3 ref = (fabs(u.y) < 0.99f) ? glm::vec3(0.f, 1.f, 0.f) : glm::vec3(1.f, 0.f, 0.f);
	glm::vec3 v = glm::normalize(glm::cross(u, ref));
	glm::vec3 w = glm::cross(u, v);

	const float TWO_PI = 6.28318530718f;
	int segmentsPerCoil = 12;
	int totalSegments = coils * segmentsPerCoil;

	glBegin(GL_LINE_STRIP);

	
	glVertex3f(p1.x, p1.y, p1.z);
	glm::vec3 startCoil = p1 + u * (length * 0.1f);
	glVertex3f(startCoil.x, startCoil.y, startCoil.z);


	float coilLength = length * 0.8f;
	for (int i = 0; i <= totalSegments; i++)
	{
		float t = (float)i / (float)totalSegments;
		float angle = t * coils * TWO_PI;

		// Optionnel : réduire légèrement le rayon si le ressort est très étiré
		float currentRadius = radius;

		glm::vec3 pt = startCoil
			+ u * (t * coilLength)
			+ (v * cosf(angle) + w * sinf(angle)) * currentRadius;

		glVertex3f(pt.x, pt.y, pt.z);
	}

	// 3. Attache droite à l'arrivée (10% restants)
	glVertex3f(p2.x, p2.y, p2.z);

	glEnd();
}


glm::vec3 randomVector(float min, float max)
{
	float x = min + (max - min) * ((rand() % 100) / 100.f);
	float y = min + (max - min) * ((rand() % 100) / 100.f);
	float z = min + (max - min) * ((rand() % 100) / 100.f);
	return glm::vec3(x, y, z);
}

void addSpring(QmParticle* p1, QmParticle* p2, float k, float restLength)
{
	QmSpring* s1 = new QmSpring(p2, k, restLength);
	QmSpring* s2 = new QmSpring(p1, k, restLength);
	s1->enabled = params.springsEnabled;
	s2->enabled = params.springsEnabled;

	pxWorld.addForceRegistry(new QmForceRegistry(p1, s1));
	pxWorld.addForceRegistry(new QmForceRegistry(p2, s2));
	springLinks.push_back({ p1, p2, false });
}

void connectClusterOfFive(const std::vector<QmParticle*>& group, int offset, float k, float restLength)
{
	addSpring(group[offset], group[offset + 2], k, restLength);
	addSpring(group[offset], group[offset + 4], k, restLength);
	addSpring(group[offset + 1], group[offset + 2], k, restLength);
	addSpring(group[offset + 2], group[offset + 3], k, restLength);
	addSpring(group[offset + 3], group[offset + 4], k, restLength);
}

QmParticle* createParticle(glm::vec3 pos, glm::vec3 vel = glm::vec3(0.f), bool withMagnetism = true)
{
	GxParticle* g = new GxParticle(randomVector(1, 0), 0.1f + 0.2f * ((rand() % 100) / 100.f), pos);
	QmParticle* p = new QmParticle(pos, vel, glm::vec3(0.f));
	p->setDamping(params.dampingEnabled ? params.dampingValue : 1.0f);

	p->setUpdater(new GxUpdater(g));
	gxWorld.addParticle(g);
	pxWorld.addBody(p);

	float k1 = 0.5f * ((rand() % 100) / 100.f);
	float k2 = 0.5f * ((rand() % 100) / 100.f);
	QmDrag* drag = new QmDrag(k1, k2);
	drag->enabled = params.dragEnabled;
	pxWorld.addForceRegistry(new QmForceRegistry(p, drag));

	if (withMagnetism && mousePointer)
	{
		QmMagnetism* mag = new QmMagnetism(20.0f, mousePointer, 1.6f, 0.5f);
		mag->enabled = params.magnetismEnabled;
		pxWorld.addForceRegistry(new QmForceRegistry(p, mag));
	}

	return p;
}

QmParticle* createParticle()
{
	glm::vec3 spawnPos = *mousePointer + randomVector(-1.0f, 1.0f);
	QmParticle* p = createParticle(spawnPos, randomVector(-3.0f, 3.0f), true);

	clickedCluster.push_back(p);
	if (clickedCluster.size() == 5)
	{
		connectClusterOfFive(clickedCluster, 0, params.springK, params.springRestLength);
		clickedCluster.clear();
	}

	return p;
}

void initScene1()
{
	mousePointer = new glm::vec3(0, 4.5, 0);

	std::vector<QmParticle*> particles;
	for (int i = 0; i < 30; i++)
	{
		glm::vec3 spawnPos = *mousePointer + randomVector(-2.0f, 2.0f);
		particles.push_back(createParticle(spawnPos, randomVector(-3.0f, 3.0f), false));
	}

	for (int i = 0; i < 30; i += 5)
	{
		connectClusterOfFive(particles, i, params.springK, params.springRestLength);
	}
	applyParamsToWorld();
}

void initScene2()
{
	mousePointer = new glm::vec3(0, 4.5, 0);
	applyParamsToWorld();
}

// ***************************** OpenGL / GLFW methods

void resetView()
{
	camRotate = 90.f;
	camDist = 30.f;
	camHeight = 0.f;
	mx = 0.f;
	my = 0.f;
	if (mousePointer) {
		delete mousePointer;
		mousePointer = NULL;
	}
}

void createDisplayListSphere()
{
	DrawListSphere = glGenLists(1);
	glNewList(DrawListSphere, GL_COMPILE);
	GLUquadricObj* sphere = gluNewQuadric();
	gluQuadricDrawStyle(sphere, GLU_FILL);
	gluQuadricNormals(sphere, GLU_SMOOTH);
	gluSphere(sphere, 1, 12, 8);
	glEndList();
}

void initLight()
{
	glEnable(GL_NORMALIZE);
	glEnable(GL_LIGHT0);

	GLfloat ambient_light[] = { 0.5f, 0.5f, 0.5f, 1.0f };
	GLfloat diffuse_light[] = { 0.6f, 0.6f, 0.6f, 1.0f };
	glLightfv(GL_LIGHT0, GL_AMBIENT, ambient_light);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse_light);

	glLightfv(GL_LIGHT0, GL_POSITION, light_pos);

	glEnable(GL_COLOR_MATERIAL);
	glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	glEnable(GL_LIGHTING);
}

void checkFPS(GLFWwindow* window, double dt)
{
	accTime += dt;
	if (accTime >= FPS_UPDATE) {
		double fps = double(fpsCount) / accTime;
		char t[200];
		sprintf_s(t, "%s, %.2f FPS", TITLE, fps);
		glfwSetWindowTitle(window, t);
		fpsCount = 0;
		accTime = 0;
	}
}

void clearWorld()
{
	gxWorld.clear();
	pxWorld.clear();
	springLinks.clear();
	clickedCluster.clear();
}

void toggleScene(int s)
{
	clearWorld();
	scene = s;
	resetView();

	switch (scene)
	{
	case 1: initScene1(); break;
	case 2: initScene2(); break;
	}
}

// ***************************** Panneau de configuration ImGui

void renderUI()
{
	ImGui_ImplOpenGL2_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();

	ImGui::SetNextWindowPos(ImVec2(15, 15), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(320, 410), ImGuiCond_FirstUseEver);

	ImGui::Begin("Parametres de Simulation");

	bool changed = false;

	// Contrôles généraux
	if (ImGui::Button(paused ? "Reprendre (Espace)" : "Pause (Espace)", ImVec2(145, 0)))
		paused = !paused;
	ImGui::SameLine();
	if (ImGui::Button("Reinitialiser", ImVec2(145, 0)))
		toggleScene(scene);

	ImGui::Text("Particules actives : %d", (int)gxWorld.getParticles().size());
	ImGui::Separator();

	// Gravité
	ImGui::Text("Gravite");
	if (ImGui::Checkbox("Activer la gravite", &params.gravityEnabled))
		changed = true;
	ImGui::BeginDisabled(!params.gravityEnabled);
	if (ImGui::SliderFloat("Intensite Y", &params.gravityY, -30.0f, 30.0f, "%.1f m/s2"))
		changed = true;
	ImGui::EndDisabled();

	ImGui::Separator();

	// Damping
	ImGui::Text("Amortissement (Damping)");
	if (ImGui::Checkbox("Activer le damping", &params.dampingEnabled))
		changed = true;
	ImGui::BeginDisabled(!params.dampingEnabled);
	if (ImGui::SliderFloat("Coefficient", &params.dampingValue, 0.900f, 1.000f, "%.4f"))
		changed = true;
	ImGui::EndDisabled();

	ImGui::Separator();

	// Forces
	ImGui::Text("Generateurs de Forces");
	if (ImGui::Checkbox("Frottement fluide (QmDrag)", &params.dragEnabled))
		changed = true;
	if (ImGui::Checkbox("Magnetisme curseur (Coulomb)", &params.magnetismEnabled))
		changed = true;
	if (ImGui::Checkbox("Ressorts (QmSpring)", &params.springsEnabled))
		changed = true;

	ImGui::Separator();

	// Paramètres des prochains ressorts générés
	ImGui::Text("Nouveaux ressorts (clic molette)");
	ImGui::SliderFloat("Raideur (k)", &params.springK, 10.0f, 250.0f, "%.0f");
	ImGui::SliderFloat("Longueur repos", &params.springRestLength, 0.5f, 8.0f, "%.1f");

	//
	ImGui::Separator();
	ImGui::Text("Stabilite temporelle");
	ImGui::Checkbox("Frame Rate Independence", &pxWorld.useDELTA);
	if (pxWorld.useDELTA)
	{
		ImGui::SliderFloat("Pas fixe (DELTA)", &pxWorld.DELTA, 0.002f, 0.05f, "%.3f s");
	}

	if (changed)
		applyParamsToWorld();

	ImGui::End();

	ImGui::Render();
	ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
}

void render()
{
	glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	gluLookAt(camDist * cos(camRotate), camHeight, camDist * sin(camRotate), 0, camHeight, 0, 0, 1, 0);
	glLightfv(GL_LIGHT0, GL_POSITION, light_pos);

	for (GxParticle* p : gxWorld.getParticles())
	{
		glPushMatrix();
		glm::vec3 color = p->getColor();
		glColor3f(color.x, color.y, color.z);
		glTranslatef(p->getPos().x, p->getPos().y, p->getPos().z);
		glScaled(p->getRadius(), p->getRadius(), p->getRadius());
		glCallList(DrawListSphere);
		glPopMatrix();
	}

	if (mousePointer) {
		glPushMatrix();
		glColor3f(1.f, 1.f, 1.f);
		glTranslatef(mousePointer->x, mousePointer->y, mousePointer->z);
		glScaled(0.1f, 0.1f, 0.1f);
		glCallList(DrawListSphere);
		glPopMatrix();
	}

	if (params.springsEnabled)
	{
		glDisable(GL_LIGHTING);
		glLineWidth(1.8f);
		glColor3f(0.85f, 0.85f, 0.85f);

		for (const SpringLink& link : springLinks)
		{
			if (link.p1 && link.p2)
			{
				drawSpring3D(link.p1->getPos(), link.p2->getPos(), 8, 0.12f);
			}
		}

		glEnable(GL_LIGHTING);
	}

	// Dessin de l'interface graphique par-dessus la scène 3D
	renderUI();
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	if (height == 0) height = 1;
	glViewport(0, 0, width, height);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	float aspect = (float)width / (float)height;
	gluPerspective(45.0, aspect, 1.0, VIEWPORT_Z);
	glMatrixMode(GL_MODELVIEW);
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
	// Ignore le clic 3D si la souris interagit avec le panneau ImGui
	if (ImGui::GetIO().WantCaptureMouse)
	{
		buttons = 0;
		return;
	}

	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) buttons = 1;
	if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_PRESS) buttons = 2;
	if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) buttons = 3;
	if (action == GLFW_RELEASE) buttons = 0;
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
	if (ImGui::GetIO().WantCaptureMouse) return;

	if (yoffset > 0) camDist /= 1.07f;
	else camDist *= 1.07f;
}

void cursor_position_callback(GLFWwindow* window, double x, double y)
{
	if (!ImGui::GetIO().WantCaptureMouse)
	{
		if (buttons == 1)
		{
			camRotate += ((float)x - mx) / 100.f;
			camHeight += ((float)y - my) * camDist / 1000.f;
		}
		if (buttons == 3)
		{
			if (mousePointer)
				*mousePointer += glm::vec3(x - mx, my - y, 0.f) / 15.f;
		}
	}

	mx = (float)x;
	my = (float)y;
}

void error_callback(int error, const char* description)
{
	fprintf(stderr, "GLFW error: %s\n", description);
}

static void character_callback(GLFWwindow* window, unsigned int codepoint)
{
	if (ImGui::GetIO().WantCaptureKeyboard) return;

	switch (codepoint)
	{
	case 'q':
		clearWorld();
		glDeleteLists(DrawListSphere, 1);
		glfwSetWindowShouldClose(window, GLFW_TRUE); break;
	case '1': toggleScene(1); break;
	case '2': toggleScene(2); break;
	case ' ': paused = !paused; break;
	}
}

void initGraphics(GLFWwindow* window)
{
	glClearColor(0.0, 0.0, 0.0, 1.0);
	glEnable(GL_DEPTH_TEST);

	int width, height;
	glfwGetFramebufferSize(window, &width, &height);
	framebuffer_size_callback(window, width, height);

	createDisplayListSphere();
	initLight();
}

// ************************** end OpenGL methods

int main(int argc, char** argv)
{
	srand((unsigned int)time(NULL));

	if (!glfwInit()) return -1;
	GLFWwindow* window = glfwCreateWindow(SCREEN_X, SCREEN_Y, TITLE, NULL, NULL);
	if (!window)
	{
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSwapInterval(0);

	glfwSetCharCallback(window, character_callback);
	glfwSetErrorCallback(error_callback);
	glfwSetCursorPosCallback(window, cursor_position_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetScrollCallback(window, scroll_callback);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	// Initialisation de Dear ImGui (install_callbacks = true chaîne automatiquement les callbacks GLFW)
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL2_Init();

	initGraphics(window);
	toggleScene(1);

	double lastTime = glfwGetTime();
	while (!glfwWindowShouldClose(window))
	{
		fpsCount++;
		double currentTime = glfwGetTime();
		float dt = (float)(currentTime - lastTime);
		lastTime = currentTime;

		checkFPS(window, dt);

		if (buttons == 2 && scene == 1 && !paused && mousePointer && !ImGui::GetIO().WantCaptureMouse)
		{
			spawnTimer += dt;
			if (spawnTimer >= SPAWN_INTERVAL)
			{
				createParticle();
				spawnTimer = 0.0f;
			}
		}
		else
		{
			spawnTimer = SPAWN_INTERVAL;
		}

		if (!paused) pxWorld.simulate(dt);
		render();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	// Nettoyage ImGui
	ImGui_ImplOpenGL2_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	clearWorld();
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}