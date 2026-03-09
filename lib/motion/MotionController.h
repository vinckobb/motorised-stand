#include <AccelStepper.h>

class MotionController
{
public:
    MotionController();

    void begin();
    void update();

    void setVelocity(float v);

    void limitTop(bool state);
    void limitBottom(bool state);

    long getPosition();
    float getVelocity();
private:
    float applySpeedCurve(float v);

    AccelStepper stepper;

    float targetVelocity = 0.0f;
    float currentVelocity = 0.0f;

    bool topLimit = false;
    bool bottomLimit = false;
};
