//
// Display a color cube
//
// Colors are assigned to each vertex and then the rasterizer interpolates
//   those colors across the triangles.  We us an orthographic projection
//   as the default projetion.

#include "cube.h"
#include "glm/glm.hpp"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtx/transform.hpp"
#include "texture.hpp"

enum eShadeMode { NO_LIGHT, GOURAUD, PHONG, NUM_LIGHT_MODE };

glm::mat4 projectMat;
glm::mat4 viewMat;
glm::mat4 modelMat = glm::mat4(1.0f);

GLuint pvmMatrixID;
GLuint projectMatrixID;
GLuint viewMatrixID;
GLuint modelMatrixID;
GLuint shadeModeID;
GLuint textureModeID;

int shadeMode = PHONG;
float rotAngle = 0.0f;
int isDrawingCar = true;
int isTexture = true;

typedef glm::vec4  color4;
typedef glm::vec4  point4;

const int WheelVertices = 36; // 2n 각기둥 (36 -> 72각기둥)
const int NumVertices = 60 + 2 * (WheelVertices*4 + 2); // 36 + 24 + 2 * (4n + 2)
const float wheel_radius = 0.1;

point4 points[NumVertices];
color4 colors[NumVertices];
point4 normals[NumVertices];
glm::vec2 texcoord[NumVertices];

glm::vec3 car_coord = { 0.0, 0.0, 0.0 };
float dirAngle = 0.0f;
int wheelAngleLevel = 0;
int carVelLevel = 0;

glm::vec3 camCoord4Car = { -0.5, 2, 0.3 };

bool printFlag = false;

unsigned int loadTexture(char const* path);
// Vertices of a unit cube centered at origin, sides aligned with axes
point4 vertices[8] = {
	point4(-0.5, -0.5, 0.5, 1.0),
	point4(-0.5, 0.5, 0.5, 1.0),
	point4(0.5, 0.5, 0.5, 1.0),
	point4(0.5, -0.5, 0.5, 1.0),
	point4(-0.5, -0.5, -0.5, 1.0),
	point4(-0.5, 0.5, -0.5, 1.0),
	point4(0.5, 0.5, -0.5, 1.0),
	point4(0.5, -0.5, -0.5, 1.0)
};

// RGBA colors
color4 vertex_colors[8] = {
	color4(0.0, 0.0, 0.0, 1.0),  // black
	color4(0.0, 1.0, 1.0, 1.0),   // cyan
	color4(1.0, 0.0, 1.0, 1.0),  // magenta
	color4(1.0, 1.0, 0.0, 1.0),  // yellow
	color4(1.0, 0.0, 0.0, 1.0),  // red
	color4(0.0, 1.0, 0.0, 1.0),  // green
	color4(0.0, 0.0, 1.0, 1.0),  // blue
	color4(1.0, 1.0, 1.0, 1.0)  // white
};

color4 color_white = color4(1.0, 1.0, 1.0, 1.0);

point4 vertex_normals[6] = {
	point4(0.0, 0.0, 1.0, 1.0), // 위
	point4(1.0, 0.0, 0.0, 1.0), // 앞
	point4(0.0, -1.0, 0.0, 1.0), // 왼
	point4(0.0, 1.0, 0.0, 1.0), // 오
	point4(0.0, 0.0, -1.0, 1.0), // 아래
	point4(-1.0, 0.0, 0.0, 1.0), // 뒤
};

//----------------------------------------------------------------------------
// 바닥(flat) 위치(position)
point4 vertex_flat_pos[9] = {
	point4(0.0, 0.0, 0.0, 1.0),
	point4(1.0, 0.0, 0.0, 1.0),
	point4(2.0, 0.0, 0.0, 1.0),
	point4(0.0, 1.0, 0.0, 1.0),
	point4(1.0, 1.0, 0.0, 1.0),
	point4(2.0, 1.0, 0.0, 1.0),
	point4(0.0, 2.0, 0.0, 1.0),
	point4(1.0, 2.0, 0.0, 1.0),
	point4(2.0, 2.0, 0.0, 1.0)
};


color4 vertex_flat_colors[2] = {

	color4(0.5, 0.5, 0.5, 1.0), // gray
	color4(1.0, 1.0, 1.0, 1.0) // white
};

//----------------------------------------------------------------------------
point4 vertex_wheel_pos[(4 * WheelVertices + 2)];

color4 vertex_wheel_colors[(4 * WheelVertices + 2)];
point4 vertex_wheel_normals[(2 * WheelVertices + 1)];
//----------------------------------------------------------------------------

// quad generates two triangles for each face and assigns colors
//    to the vertices
int Index = 0;
void
quad(int a, int b, int c, int d, int norm, glm::vec2 tcoord) // TODO textcoord 4개
{
	printf("QUAD : %d \n", Index);
	colors[Index] = vertex_colors[a]; points[Index] = vertices[a];
	normals[Index] = vertex_normals[norm]; texcoord[Index] = tcoord; Index++;
	colors[Index] = vertex_colors[b]; points[Index] = vertices[b];
	normals[Index] = vertex_normals[norm]; texcoord[Index] = tcoord; Index++;
	colors[Index] = vertex_colors[c]; points[Index] = vertices[c];
	normals[Index] = vertex_normals[norm]; texcoord[Index] = tcoord; Index++;
	colors[Index] = vertex_colors[a]; points[Index] = vertices[a];
	normals[Index] = vertex_normals[norm]; texcoord[Index] = tcoord; Index++;
	colors[Index] = vertex_colors[c]; points[Index] = vertices[c];
	normals[Index] = vertex_normals[norm]; texcoord[Index] = tcoord; Index++;
	colors[Index] = vertex_colors[d]; points[Index] = vertices[d];
	normals[Index] = vertex_normals[norm]; texcoord[Index] = tcoord; Index++;
}

//----------------------------------------------------------------------------

// generate 12 triangles: 36 vertices and 36 colors
void
colorcube()
{
	quad(1, 0, 3, 2, 0, glm::vec2(0.0, 0.0));
	quad(2, 3, 7, 6, 1, glm::vec2(0.0, 0.0));
	quad(3, 0, 4, 7, 2, glm::vec2(0.0, 0.0));
	quad(6, 5, 1, 2, 3, glm::vec2(0.0, 0.0));
	quad(4, 5, 6, 7, 4, glm::vec2(0.0, 0.0));
	quad(5, 4, 0, 1, 5, glm::vec2(0.0, 0.0));

}

//----------------------------------------------------------------------------
glm::vec2 flatTexCoord(int n) {
	point4 p = vertex_flat_pos[n];
	printf("%d번 : %f, %f\n", n, p[0], p[1]);
	return glm::vec2(p[0]/4.0, p[1]/4.0);
}

void 
flat_square(int a, int b, int c, int d, int col) {
	colors[Index] = vertex_flat_colors[col]; points[Index] = vertex_flat_pos[a];
	normals[Index] = vertex_normals[0]; texcoord[Index] = flatTexCoord(a); Index++;
	colors[Index] = vertex_flat_colors[col]; points[Index] = vertex_flat_pos[b];
	normals[Index] = vertex_normals[0]; texcoord[Index] = flatTexCoord(b); Index++;
	colors[Index] = vertex_flat_colors[col]; points[Index] = vertex_flat_pos[c];
	normals[Index] = vertex_normals[0]; texcoord[Index] = flatTexCoord(c);; Index++;
	colors[Index] = vertex_flat_colors[col]; points[Index] = vertex_flat_pos[a];
	normals[Index] = vertex_normals[0]; texcoord[Index] = flatTexCoord(a);; Index++;
	colors[Index] = vertex_flat_colors[col]; points[Index] = vertex_flat_pos[c]; 
	normals[Index] = vertex_normals[0]; texcoord[Index] = flatTexCoord(c);; Index++;
	colors[Index] = vertex_flat_colors[col]; points[Index] = vertex_flat_pos[d];
	normals[Index] = vertex_normals[0]; texcoord[Index] = flatTexCoord(d);; Index++;
}

void
flat() {
	
	flat_square(0, 1, 4, 3, 0);
	flat_square(1, 2, 5, 4, 1);
	flat_square(3, 4, 7, 6, 1);
	flat_square(4, 5, 8, 7, 0);
}

//----------------------------------------------------------------------------
void
initWheel() {
	float red = 0.0;
	float blue = 0.0;

	// cap의 중점
	vertex_wheel_pos[0]						= point4( 0.0, 0.5, 0.0, 1.0 );
	vertex_wheel_colors[0]					= color4(1.0, 0.0, 1.0, 1.0);
	vertex_wheel_pos[2*WheelVertices + 1]	= point4( 0.0, -0.5, 0.0, 1.0 );
	vertex_wheel_colors[2 * WheelVertices + 1] = color4(1.0, 0.5, 1.0, 1.0);

	// 원기둥 원 둘레의 꼭짓점들 포지션 (+색깔) 계산하기
	for (int i = 1; i <= (2 * WheelVertices); i++) {
		red = glm::abs(1.0 - (float)i / WheelVertices);
		blue = glm::min(1.0, glm::max(0.0, 1.0 - red));

		vertex_wheel_colors[i] = color4(red, 0.0, blue, 1.0);
		vertex_wheel_pos[i]					= point4(0.5 * glm::cos(i* glm::pi<float>()/(float)WheelVertices), 0.5,
													0.5 * glm::sin(i * glm::pi<float>() / (float)WheelVertices), 1.0 );		

		vertex_wheel_colors[2 * WheelVertices + 1 + i] = color4(red, 0.5, blue, 1.0);
		vertex_wheel_pos[2* WheelVertices+1+i]= point4(0.5 * glm::cos(i * glm::pi<float>() / (float)WheelVertices), -0.5,
													0.5 * glm::sin(i * glm::pi<float>() / (float)WheelVertices), 1.0);
	}
	for (int i = 1; i <= 2 * WheelVertices; i++) {
		vertex_wheel_normals[i] = point4(0.5 * glm::cos(i * glm::pi<float>() / (float)WheelVertices), 0.0,
										0.5 * glm::sin(i * glm::pi<float>() / (float)WheelVertices), 1.0);
	}
}

void
wheelCap() {
	// p0 : 1st center	
	colors[Index] = vertex_wheel_colors[0]; 
	points[Index] = vertex_wheel_pos[0]; 
	normals[Index] = vertex_normals[3]; // = +y (바퀴 캡 바깥쪽)
	texcoord[Index] = glm::vec2(0.0, 0.0);
	Index++; 

	// p1 ~ p2n
	for (int i = 1; i <= (2 * WheelVertices); i++) {		
		colors[Index] = vertex_wheel_colors[i];
		points[Index] = vertex_wheel_pos[i];
		normals[Index] = vertex_normals[3]; // = +y (바퀴 캡 바깥쪽)
		texcoord[Index] = glm::vec2(0.0, 0.0);
		Index++;
	}
	// p(2n+1) : 아래쪽 원 중심
	colors[Index] = color4(1.0, 0.0, 1.0, 1.0); 
	points[Index] = vertex_wheel_pos[2 * WheelVertices + 1]; 
	normals[Index] = vertex_normals[2]; // = -y (바퀴 캡 바깥쪽)
	texcoord[Index] = glm::vec2(0.0, 0.0);
	Index++; 

	for (int i = 1; i <= (2 * WheelVertices); i++) {		
		colors[Index] = vertex_wheel_colors[2 * WheelVertices + 1 + i];
		points[Index] = vertex_wheel_pos[2 * WheelVertices + 1 + i];
		normals[Index] = vertex_normals[2]; // = -y (바퀴 캡 바깥쪽)
		texcoord[Index] = glm::vec2(0.0, 0.0);
		Index++;
	}
	/*
	float red = 0.0;
	float blue = 0.0;
	colors[Index] = color4(1.0, 0.0, 1.0, 1.0); points[Index] = vertex_wheel_pos[0]; Index++; // p0 : 1st center	
	for (int i = 1; i <= (2 * WheelVertices); i++) {
		red = glm::abs(1.0 - (float)i / WheelVertices);
		blue = glm::min(1.0, glm::max(0.0, 1.0 - red));
		colors[Index] = color4(red, 0.0, blue, 1.0);
		points[Index] = vertex_wheel_pos[i]; Index++;
	}

	colors[Index] = color4(1.0, 0.0, 1.0, 1.0); points[Index] = vertex_wheel_pos[2 * WheelVertices + 1]; Index++; // p(2n+1) : 2nd center
	for (int i = 1; i <= (2 * WheelVertices); i++) {
		red = glm::abs(1.0 - (float)i / WheelVertices);
		blue = glm::min(1.0, glm::max(0.0, 1.0 - red));
		colors[Index] = color4(red, 0.0, blue, 1.0);
		points[Index] = vertex_wheel_pos[2 * WheelVertices + 1 + i]; Index++;
	}*/
}

void
wheelSide() {
	
	for (int i = 1; i <= (2 * WheelVertices); i++) {	

		colors[Index] = vertex_wheel_colors[i];
		points[Index] = vertex_wheel_pos[i]; 
		normals[Index] = vertex_wheel_normals[i];
		texcoord[Index] = glm::vec2(0.0, 0.0);
		Index++; // upper

		colors[Index] = vertex_wheel_colors[2 * WheelVertices + 1 + i];
		points[Index] = vertex_wheel_pos[2 * WheelVertices + 1 + i];
		normals[Index] = vertex_wheel_normals[i];
		texcoord[Index] = glm::vec2(0.0, 0.0);
		Index++; // down
	}

	// 마감부분
	colors[Index] = vertex_wheel_colors[1];	
	points[Index] = vertex_wheel_pos[1]; 
	normals[Index] = vertex_wheel_normals[1];
	texcoord[Index] = glm::vec2(0.0, 0.0);
	Index++;

	colors[Index] = vertex_wheel_colors[2 * WheelVertices + 2];	
	points[Index] = vertex_wheel_pos[2 * WheelVertices + 2];
	normals[Index] = vertex_wheel_normals[1];
	texcoord[Index] = glm::vec2(0.0, 0.0);
	Index++;
}

void
wheel() {
	initWheel();
	wheelCap();
	wheelSide();
}


//----------------------------------------------------------------------------
// OpenGL initialization
void
init()
{
	colorcube();	
	flat();
	wheel();
	
	// Create a vertex array object
	GLuint vao;
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);

	// Create and initialize a buffer object
	GLuint buffer;
	glGenBuffers(1, &buffer);
	glBindBuffer(GL_ARRAY_BUFFER, buffer);

	glBufferData(GL_ARRAY_BUFFER, sizeof(points) + sizeof(colors) + sizeof(normals) + sizeof(texcoord),
		NULL, GL_STATIC_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(points), points);
	glBufferSubData(GL_ARRAY_BUFFER, sizeof(points), sizeof(colors), colors);
	glBufferSubData(GL_ARRAY_BUFFER, sizeof(points) + sizeof(colors), sizeof(normals), normals);
	glBufferSubData(GL_ARRAY_BUFFER, sizeof(points) + sizeof(colors) + sizeof(normals), sizeof(texcoord), texcoord);
	// Load shaders and use the resulting shader program
	GLuint program = InitShader("src/vshader.glsl", "src/fshader.glsl");
	glUseProgram(program);

	// set up vertex arrays
	GLuint vPosition = glGetAttribLocation(program, "vPosition");
	glEnableVertexAttribArray(vPosition);
	glVertexAttribPointer(vPosition, 4, GL_FLOAT, GL_FALSE, 0,
		BUFFER_OFFSET(0));

	GLuint vColor = glGetAttribLocation(program, "vColor");
	glEnableVertexAttribArray(vColor);
	glVertexAttribPointer(vColor, 4, GL_FLOAT, GL_FALSE, 0,
		BUFFER_OFFSET(sizeof(points)));

	GLuint vNormal = glGetAttribLocation(program, "vNormal");
	glEnableVertexAttribArray(vNormal);
	glVertexAttribPointer(vNormal, 4, GL_FLOAT, GL_FALSE, 0,
		BUFFER_OFFSET(sizeof(points)+sizeof(colors)));

	GLuint vTexCoord = glGetAttribLocation(program, "vTexCoord");
	glEnableVertexAttribArray(vTexCoord);
	glVertexAttribPointer(vTexCoord, 2, GL_FLOAT, GL_FALSE, 0,
		BUFFER_OFFSET(sizeof(points) + sizeof(colors)+sizeof(normals)));

	// TODO mPVM -> P, V, M 분리 및 shadeMode 선택
	projectMatrixID = glGetUniformLocation(program, "mProject");
	projectMat = glm::perspective(glm::radians(65.0f), 1.0f, 0.1f, 100.0f);
	glUniformMatrix4fv(projectMatrixID, 1, GL_FALSE, &projectMat[0][0]);

	viewMatrixID = glGetUniformLocation(program, "mView");
	viewMat = glm::lookAt(glm::vec3(1, 3, 0.1), car_coord, glm::vec3(0, 0, 1));
	glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE, &viewMat[0][0]);

	modelMatrixID = glGetUniformLocation(program, "mModel");
	modelMat = glm::mat4(1.0f);
	glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMat[0][0]);

	shadeModeID = glGetUniformLocation(program, "shadeMode");
	glUniform1i(shadeModeID, shadeMode);

	textureModeID = glGetUniformLocation(program, "isTexture");
	glUniform1i(textureModeID, isTexture);

	GLuint Texture = loadBMP_custom("flat.bmp");
	GLuint TextureID = glGetUniformLocation(program, "sphereTexture");
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, Texture);
	glUniform1i(TextureID, 0);
	/*
	pvmMatrixID = glGetUniformLocation(program, "mPVM");

	projectMat = glm::perspective(glm::radians(65.0f), 1.0f, 0.1f, 100.0f);   // 프로젝션 메트릭스. 각각 시야각(65도), 종횡비(1:1), near, far
	viewMat = glm::lookAt(glm::vec3(1, 3, 0.1), car_coord, glm::vec3(0, 0, 1)); // 카메라 메트릭스
	*/
	glEnable(GL_DEPTH_TEST);
	glClearColor(0.0, 0.0, 0.0, 1.0);
}

//----------------------------------------------------------------------------
void drawWheel(glm::mat4 carMat) {
	glUniform1i(textureModeID, 0); // no texture on wheels
	glm::mat4 modelMat, pvmMat;
	glm::vec3 wheelPos[4];

	wheelPos[0] = glm::vec3(0.3, 0.24, -0.1); // rear right
	wheelPos[1] = glm::vec3(0.3, -0.24, -0.1); // rear left
	wheelPos[2] = glm::vec3(-0.3, 0.24, -0.1); // front right
	wheelPos[3] = glm::vec3(-0.3, -0.24, -0.1); // front left

	for (int i = 0; i < 4; i++)
	{
		modelMat = glm::translate(carMat, wheelPos[i]);  //P*V*C*T*S*v
		modelMat = glm::scale(modelMat, glm::vec3(0.2, 0.1, 0.2));
		modelMat = glm::rotate(modelMat, rotAngle, glm::vec3(0, 1, 0));
		modelMat = glm::rotate(modelMat, glm::radians(wheelAngleLevel*15.0f), glm::vec3(0, 0, 1));
		glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMat[0][0]);
		//pvmMat = projectMat * viewMat * modelMat;
		//glUniformMatrix4fv(pvmMatrixID, 1, GL_FALSE, &pvmMat[0][0]);
		
		glDrawArrays(GL_TRIANGLE_FAN, 60, 2 * WheelVertices + 1); // upper cap
		glDrawArrays(GL_TRIANGLE_FAN, 60 + 2 * WheelVertices + 1, 2 * WheelVertices + 1); // downer cap

		glDrawArrays(GL_TRIANGLE_STRIP, 60 + 4 * WheelVertices + 2, 4 * WheelVertices + 2); // wheel side

		
	}
}

void drawCar(glm::mat4 carMat)
{
	glUniform1i(textureModeID, 0); // no texture on car body

	glm::mat4 modelMat, pvmMat;


	// Car 종속 Camera 위치 세팅
	viewMat = glm::lookAt(car_coord+camCoord4Car, car_coord, glm::vec3(0, 0, 1));
	glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE, &viewMat[0][0]);


	// car body
	modelMat = glm::scale(carMat, glm::vec3(1, 0.6, 0.2));
	glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMat[0][0]);
	//pvmMat = projectMat * viewMat * modelMat;
	//glUniformMatrix4fv(pvmMatrixID, 1, GL_FALSE, &pvmMat[0][0]);
	glDrawArrays(GL_TRIANGLES, 0, 36);

	// car top
	modelMat = glm::translate(carMat, glm::vec3(0, 0, 0.2));  //P*V*C*T*S*v
	modelMat = glm::scale(modelMat, glm::vec3(0.5, 0.6, 0.2));
	glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMat[0][0]);
	//pvmMat = projectMat * viewMat * modelMat;
	//glUniformMatrix4fv(pvmMatrixID, 1, GL_FALSE, &pvmMat[0][0]);
	glDrawArrays(GL_TRIANGLES, 0, 36);
	
}


void drawFlat() {
	glUniform1i(textureModeID, isTexture); // texture only on the floor
	glm::mat4 pvmMat;
	glm::mat4 flat_modelMat;
	float scale_ratio = 1.0f;
	for (int i = -4; i < 5; i++) {
		for (int j = -4; j < 5; j++) {
			flat_modelMat = glm::translate(glm::mat4(1.0f), glm::vec3(2.0 * scale_ratio * i, 2.0 * scale_ratio * j, -0.2));
			glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &flat_modelMat[0][0]);
			//pvmMat = projectMat * viewMat*glm::translate(glm::mat4(1.0f), glm::vec3(2.0*scale_ratio*i, 2.0 * scale_ratio * j, -0.2));
			//glUniformMatrix4fv(pvmMatrixID, 1, GL_FALSE, &pvmMat[0][0]);
			glDrawArrays(GL_TRIANGLES, 36, 24);
		}
	}
}


void display(void)
{

	glm::mat4 worldMat, pvmMat;
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//worldMat = glm::rotate(glm::mat4(1.0f), rotAngle, glm::vec3(1.0f, 1.0f, 0.0f)); // unit 메트릭스에, x, y =1 방향 축으로 rotAngle만큼 회전
	worldMat = glm::translate(glm::mat4(1.0f), car_coord);
	worldMat = glm::rotate(worldMat, dirAngle, glm::vec3(0.0f, 0.0f, 1.0f));

	if (isDrawingCar)
	{
		drawCar(worldMat);
		drawFlat();
		drawWheel(worldMat);
	}
	else
	{
		pvmMat = projectMat * viewMat * worldMat;
		glUniformMatrix4fv(pvmMatrixID, 1, GL_FALSE, &pvmMat[0][0]);
		glDrawArrays(GL_TRIANGLES, 0, NumVertices);
	}
	if (!printFlag) {
		for (int i = 0; i < NumVertices; i++) {
			printf("%d : %f, %f\n", i, texcoord[i].x, texcoord[i].y);
		}
		printFlag = true;
	}
	glutSwapBuffers();
}

//----------------------------------------------------------------------------

void idle()
{
	static int prevTime = glutGet(GLUT_ELAPSED_TIME);
	int currTime = glutGet(GLUT_ELAPSED_TIME);

	// 1 tick
	if (abs(currTime - prevTime) >= 20)
	{
		float t = abs(currTime - prevTime);

		float d = t * carVelLevel / 1000.0f;
		// 차 축 회전
		//dirAngle += glm::asin(d * glm::sin(glm::radians(wheelAngleLevel * 15.0f)) / 0.6);
		
		// 속도 반영한 위치 변화
		/*car_coord[0] += (d + d * glm::cos(glm::radians(wheelAngleLevel * 15.0f))) / 2;
		car_coord[1] += (d * glm::sin(glm::radians(wheelAngleLevel * 15.0f))) / 2;*/
		car_coord[0] += t * carVelLevel * glm::cos(dirAngle) / 1000.0f;
		car_coord[1] += t * carVelLevel * glm::sin(dirAngle) / 1000.0f;

		// 속도 반영한 바퀴 회전
		// delta d = t * carVelLevel / 1000.0f
		//rotAngle += glm::radians(t*360.0f / 10000.0f);
		rotAngle += t * carVelLevel / ( wheel_radius * 1000.0f );
		
		prevTime = currTime;
		glutPostRedisplay();
		
		
	}
}

//----------------------------------------------------------------------------

void
keyboard(unsigned char key, int x, int y)
{
	switch (key) {
	case 'c': case 'C':
		isDrawingCar = !isDrawingCar;
		break;
	case 033:  // Escape key
	case 'q': case 'Q':
		exit(EXIT_SUCCESS);
		break;
	case 'w': case 'W': 
		carVelLevel = glm::min(3, carVelLevel + 1);
		break;
	case 's': case 'S':
		carVelLevel = glm::max(-3, carVelLevel - 1);
		break;
	case 'a': case 'A':
		//wheelAngleLevel = glm::min(3, wheelAngleLevel + 1);		
		dirAngle += glm::radians(10.0f);
		if (dirAngle > glm::radians(360.0f)) {
			dirAngle -= glm::radians(360.0f);
		}
		break;
	case 'd': case 'D':
		//wheelAngleLevel = glm::max(-3, wheelAngleLevel - 1);		
		dirAngle -= glm::radians(10.0f);
		if (dirAngle < 0) {
			dirAngle += glm::radians(360.0f);
		}
		break;
	case 't': case 'T':
		isTexture = !isTexture;
		glUniform1i(textureModeID, isTexture);
		glutPostRedisplay();
		break;
	case 'l': case 'L':
		shadeMode = (++shadeMode % NUM_LIGHT_MODE);
		glUniform1i(shadeModeID, shadeMode);
		glutPostRedisplay();
		break;
	}
}

//----------------------------------------------------------------------------

void resize(int w, int h)
{
	float ratio = (float)w / (float)h;
	glViewport(0, 0, w, h);

	projectMat = glm::perspective(glm::radians(65.0f), ratio, 0.1f, 100.0f);

	glutPostRedisplay();
}

//----------------------------------------------------------------------------

int
main(int argc, char **argv)
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
	glutInitWindowSize(512, 512);
	glutInitContextVersion(3, 2);
	glutInitContextProfile(GLUT_CORE_PROFILE);
	glutCreateWindow("Color Car");

	glewInit();

	init();

	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);
	glutReshapeFunc(resize);
	glutIdleFunc(idle);

	glutMainLoop();
	return 0;
}



