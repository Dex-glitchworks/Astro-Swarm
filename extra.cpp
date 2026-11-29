#include <raylib.h>
#include <vector>

const int SCREEN_WIDTH = 600;
const int SCREEN_HEIGHT = 500;
int xcoord = 0;
int ycoord = 250;
int count = 0;
void score_counter(){
    DrawText(TextFormat("Score : %i", count), 150, 450, 20, WHITE);
}

class ball {
public:
    // 1. Changed to float so delta-time movement stays completely smooth
    float ballx = SCREEN_WIDTH / 2.0f;
    float bally = SCREEN_HEIGHT / 2.0f;
    float speed = 200.0f;
    int radius = 10;
    float dirX = 1.0f;
    float dirY = 1.0f;
    void ball_movement()
    {   
        float time = GetFrameTime();
        
        // Move the ball based on its current direction
        ballx += speed * dirX * time;
        bally += speed * dirY * time;

        // Collision with Right Wall or Left Wall
        if (ballx + radius >= SCREEN_WIDTH || ballx - radius <= 0) {
            dirX *= -1.0f; // Reverse horizontal direction
        }
        
        // Collision with Bottom Wall or Top Wall
        if (bally + radius >= SCREEN_HEIGHT || bally - radius <= 0) {
            dirY *= -1.0f; // Reverse vertical direction
        }
    }
    bool collision(){
        return CheckCollisionCircleRec({(float)ballx,(float)bally},radius,{(float)xcoord,(float)ycoord,10,50});
        }
};

class paddle{
    public:
        float deltaTime = GetFrameTime();
        int xcoord = 0;
        int ycoord = 250;
        void generate(){
            DrawRectangle(xcoord,ycoord,10,50,WHITE);
        }
        void Movement(){
            if(IsKeyDown(KEY_W)){
                ycoord-=5;
                if(ycoord<0){
                    ycoord = 0;
                }
            }
            if(IsKeyDown(KEY_S)){
                ycoord+=5;
                if(ycoord + 50 > SCREEN_HEIGHT){
                    ycoord = SCREEN_HEIGHT-50;
                }
            }
        }


};

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "PONG");
    SetTargetFPS(60);
    ball Ball; 
    paddle Pad;

    while (WindowShouldClose() == false) {
        Ball.ball_movement();
        if(Ball.collision() == true){
            count+=10;
        }
        BeginDrawing();
        ClearBackground(BLACK);
        DrawCircle((int)Ball.ballx, (int)Ball.bally, Ball.radius, WHITE);
        Pad.generate();
        Pad.Movement();
        DrawLine(300,0,300,500,WHITE);
        score_counter();        
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
