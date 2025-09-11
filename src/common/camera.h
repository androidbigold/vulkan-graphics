#ifndef __CAMERA_H__
#define __CAMERA_H__

#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GL/gl.h>

enum Camera_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT
};

// initial config of camera
const GLfloat YAW         = -90.0f;  // angle 0 is face to camera's right hand
const GLfloat PITCH       =  0.0f;
const GLfloat SPEED       =  3.0f;
const GLfloat SENSITIVITY =  0.25f;
const GLfloat ZOOM        =  45.0f;

class Camera
{
public:
    // Camera Attributes
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;
    // Eular Angles (Ignore roll to simplify camera system)
    GLfloat Yaw;  // the angle between X axis and XY plane
    GLfloat Pitch;  // the angle between Y axis and XZ plane
    // Camera options
    GLfloat MovementSpeed;
    GLfloat MouseSensitivity;
    GLfloat Zoom;

    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), GLfloat yaw = YAW, GLfloat pitch = PITCH);
    
    Camera(GLfloat posX, GLfloat posY, GLfloat posZ, GLfloat upX, GLfloat upY, GLfloat upZ, GLfloat yaw, GLfloat pitch);
    
    glm::mat4 GetViewMatrix();
    
    void ProcessKeyboard(Camera_Movement direction, GLfloat deltaTime);
    void ProcessMouseMovement(GLfloat xoffset, GLfloat yoffset, GLboolean constrainPitch = true);
    void ProcessMouseScroll(GLfloat yoffset);

private:
    void updateCameraVectors();
};

#endif  /* __CAMERA_H__ */