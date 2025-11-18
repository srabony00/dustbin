#include <GL/glut.h>
#include <iostream>
#include <string>
using namespace std;

/*
Behavior implemented:
- bin1 starts immediately (active)
- bin2 becomes active after a small visual delay (~2 seconds)
- bin1 fills slightly faster than bin2
- bins always keep filling (even while truck is moving)
- truck ONLY dispatches when a bin becomes FULL (i.e., a transition from <100 to >=100)
- if a bin becomes full while a truck is moving, we set nextDispatch = true
- when truck reaches collection point it empties any full bins there
- after truck finishes, if nextDispatch==true and a bin is still full, it dispatches next
- no random truck movement
*/

// ===== Globals =====
float truckX = -1.5f;
bool truckMoving = false;
bool nextDispatch = false;
int reportCount = 0;

// To detect transitions (so we dispatch only when it becomes full, not while it stays full)
bool prevFull1 = false;
bool prevFull2 = false;

// small delay counter for starting bin2
int delayCounter = 0;
const int DELAY_TICKS = 50; // ~50 * 40ms = 2000ms (2 seconds)

// ===== Utility =====
void drawText(const char* text,float x,float y,float r,float g,float b){
    glColor3f(r,g,b);
    glRasterPos2f(x,y);
    for(int i=0; text[i] != '\0'; ++i) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, text[i]);
}

// ===== Dustbin class =====
class Dustbin {
public:
    float x, y;
    float level; // 0..100
    bool active; // whether this bin's filling is active (bin2 starts inactive for delay)
    string name;

    Dustbin(const string &n, float px, float py) : x(px), y(py), level(0.0f), active(false), name(n) {}

    void increase(float rate) {
        if(active && level < 100.0f) {
            level += rate;
            if(level > 100.0f) level = 100.0f;
        }
    }

    void draw() {
        // bin body
        glColor3f(0.5f, 0.5f, 0.5f);
        glBegin(GL_POLYGON);
            glVertex2f(x, y); glVertex2f(x + 0.15f, y);
            glVertex2f(x + 0.15f, y + 0.4f); glVertex2f(x, y + 0.4f);
        glEnd();

        // fill level
        float h = (level / 100.0f) * 0.4f;
        if(level < 50.0f) glColor3f(0.0f, 1.0f, 0.0f);
        else if(level < 100.0f) glColor3f(1.0f, 1.0f, 0.0f);
        else glColor3f(1.0f, 0.0f, 0.0f);

        glBegin(GL_POLYGON);
            glVertex2f(x, y);
            glVertex2f(x + 0.15f, y);
            glVertex2f(x + 0.15f, y + h);
            glVertex2f(x, y + h);
        glEnd();

        drawText(name.c_str(), x, y - 0.08f, 1, 1, 1);
    }

    bool isFull() const { return level >= 100.0f - 1e-6f; }
    void empty() { level = 0.0f; }
};

Dustbin bin1("Dustbin 1", -0.5f, -0.2f);
Dustbin bin2("Dustbin 2", -0.2f, -0.2f);

// ===== Monitor (unchanged) =====
class Monitor {
public:
    void showStatus(Dustbin &b1, Dustbin &b2) {
        glColor3f(0.1f,0.1f,0.1f);
        glBegin(GL_POLYGON);
            glVertex2f(0.65f,0.2f); glVertex2f(1.0f,0.2f);
            glVertex2f(1.0f,-0.3f); glVertex2f(0.65f,-0.3f);
        glEnd();

        drawText("LIVE MONITORING", 0.7f, 0.15f, 0,1,1);

        string info1 = b1.name + ": " + to_string((int)b1.level) + "%";
        drawText(info1.c_str(), 0.7f, 0.05f, 1,1,1);
        if(b1.level < 50) drawText("Status: Normal", 0.7f, -0.02f, 0,1,0);
        else if(b1.level < 100) drawText("Status: Warning", 0.7f, -0.02f, 1,1,0);
        else drawText("Status: FULL", 0.7f, -0.02f, 1,0,0);

        string info2 = b2.name + ": " + to_string((int)b2.level) + "%";
        drawText(info2.c_str(), 0.7f, -0.12f, 1,1,1);
        if(b2.level < 50) drawText("Status: Normal", 0.7f, -0.19f, 0,1,0);
        else if(b2.level < 100) drawText("Status: Warning", 0.7f, -0.19f, 1,1,0);
        else drawText("Status: FULL", 0.7f, -0.19f, 1,0,0);
    }
};
Monitor monitor;

// ===== Drawing truck and system (unchanged look) =====
void drawTruck(float x, float y) {
    glColor3f(0.1f, 0.1f, 0.8f);
    glBegin(GL_POLYGON);
        glVertex2f(x,y); glVertex2f(x+0.25f,y);
        glVertex2f(x+0.25f,y+0.12f); glVertex2f(x,y+0.12f);
    glEnd();

    glColor3f(0.3f,0.3f,0.9f);
    glBegin(GL_POLYGON);
        glVertex2f(x+0.15f,y+0.06f); glVertex2f(x+0.25f,y+0.06f);
        glVertex2f(x+0.25f,y+0.12f); glVertex2f(x+0.15f,y+0.12f);
    glEnd();

    glColor3f(0,0,0);
    glBegin(GL_POLYGON);
        glVertex2f(x+0.03f,y-0.02f); glVertex2f(x+0.07f,y-0.02f);
        glVertex2f(x+0.07f,y); glVertex2f(x+0.03f,y);
    glEnd();

    glBegin(GL_POLYGON);
        glVertex2f(x+0.18f,y-0.02f); glVertex2f(x+0.22f,y-0.02f);
        glVertex2f(x+0.22f,y); glVertex2f(x+0.18f,y);
    glEnd();
}

void drawSystem() {
    glColor3f(0.2f,0.6f,0.2f);
    glBegin(GL_POLYGON);
        glVertex2f(-0.6f,-0.7f); glVertex2f(-0.4f,-0.7f);
        glVertex2f(-0.4f,-0.55f); glVertex2f(-0.6f,-0.55f);
    glEnd();
    drawText("Microcontroller",-0.65f,-0.75f,1,1,1);

    glColor3f(0.2f,0.2f,0.6f);
    glBegin(GL_POLYGON);
        glVertex2f(-0.2f,-0.7f); glVertex2f(0.2f,-0.7f);
        glVertex2f(0.2f,-0.55f); glVertex2f(-0.2f,-0.55f);
    glEnd();
    drawText("Central Computer",-0.18f,-0.75f,1,1,1);

    glColor3f(1,1,1);
    glBegin(GL_LINES);
        glVertex2f(-0.4f,-0.62f); glVertex2f(-0.2f,-0.62f);
    glEnd();
    drawText("->",-0.32f,-0.60f,1,1,0);

    glColor3f(0.6f,0.2f,0.2f);
    glBegin(GL_POLYGON);
        glVertex2f(0.35f,-0.7f); glVertex2f(0.6f,-0.7f);
        glVertex2f(0.6f,-0.55f); glVertex2f(0.35f,-0.55f);
    glEnd();
    drawText("Alert System",0.36f,-0.75f,1,1,1);

    if(bin1.isFull()) drawText("ALERT: Dustbin 1 FULL!",0.36f,-0.82f,1,0,0);
    if(bin2.isFull()) drawText("ALERT: Dustbin 2 FULL!",0.36f,-0.90f,1,0,0);
}

// ===== Display =====
void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    bin1.draw();
    bin2.draw();
    if(truckMoving) drawTruck(truckX, -0.05f);
    drawSystem();
    monitor.showStatus(bin1, bin2);

    string report = "Truck Trips: " + to_string(reportCount);
    drawText(report.c_str(), -0.9f, 0.85f, 1,1,0);

    glutSwapBuffers();
}

// ===== Timer logic =====
void timer(int) {
    // 1) Activate bin2 after visual delay (approx 2 seconds)
    delayCounter++;
    if(delayCounter > DELAY_TICKS) bin2.active = true;
    // bin1 active from start
    bin1.active = true;

    // 2) Fill rates (slightly faster for bin1)
    // Use different rates when truck is moving vs idle for smoother effect
    if(!truckMoving) {
        bin1.increase(0.50f); // per tick (40ms) -> adjustable
        bin2.increase(0.35f);
    } else {
        // While truck moving, bins still fill but slightly slower
        bin1.increase(0.18f);
        bin2.increase(0.12f);
    }

    // 3) Detect newly-full transitions (dispatch only on transition)
    bool nowFull1 = bin1.isFull();
    bool nowFull2 = bin2.isFull();

    bool newlyFull1 = (nowFull1 && !prevFull1);
    bool newlyFull2 = (nowFull2 && !prevFull2);

    // 4) If truck idle and some bin has become full (transition) -> dispatch immediately
    if(!truckMoving) {
        if(newlyFull1 || newlyFull2) {
            truckMoving = true;
            truckX = -1.5f;
            reportCount++;
        }
    } else {
        // 5) If truck already moving and a bin newly becomes full -> queue next
        if(newlyFull1 || newlyFull2) {
            nextDispatch = true;
        }
    }

    // 6) Move truck only when truckMoving == true
    if(truckMoving) {
        truckX += 0.01f; // truck speed (adjustable)

        // when truck reaches collect zone, empty any full bins
        if(truckX > -0.3f && truckX < -0.25f) {
            if(bin1.isFull()) bin1.empty();
            if(bin2.isFull()) bin2.empty();
        }

        // when truck exits screen, stop and dispatch queued truck only if a bin is full now
        if(truckX > 1.5f) {
            truckMoving = false;

            if(nextDispatch) {
                // only actually dispatch if at least one bin is still full
                if(bin1.isFull() || bin2.isFull()) {
                    nextDispatch = false;
                    truckMoving = true;
                    truckX = -1.5f;
                    reportCount++;
                } else {
                    // cleared: no need to dispatch; reset queue
                    nextDispatch = false;
                }
            }
        }
    }

    // 7) Update prevFull flags AFTER handling dispatch logic
    prevFull1 = nowFull1;
    prevFull2 = nowFull2;

    // 8) redraw & next timer
    glutPostRedisplay();
    glutTimerFunc(40, timer, 0); // 40 ms tick -> smoother/slower overall
}

// ===== Init & Main =====
void init() {
    glClearColor(0,0,0,1);
    glMatrixMode(GL_PROJECTION);
    gluOrtho2D(-1,1,-1,1);
    // Ensure initial states
    bin1.active = true;
    bin2.active = false; // will start after delay
    prevFull1 = bin1.isFull();
    prevFull2 = bin2.isFull();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB);
    glutInitWindowSize(900,700);
    glutCreateWindow("Automated Waste Management System - FINAL");
    init();
    glutDisplayFunc(display);
    glutTimerFunc(0, timer, 0);
    glutMainLoop();
    return 0;
}
