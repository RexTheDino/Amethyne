//
//  Basketball_Launch.cpp
//  Amethyne
//
//  Created by AnshuDiya on 11/22/26.
//

#include "Basketball_Launch.hpp"

using namespace std;

const float g_const = -9.8f;

float motionCalculation::returnDistFromGoal(float angleShotAt, float initialVelocity, float goalPos, float goalRadius){
    
    float initialY_velocity = sin(angleShotAt)*initialVelocity;
    float totalTime = 2*(initialY_velocity/abs(g_const));
float dist_travelled = (cos(angleShotAt)*initialVelocity)*totalTime;//2*cos(angleShotAt)*initial_vel^2/g ~~ (2 -angleShotAt^2 *initial_vel^2)/g -- angleShotAt^2 * initialVec^2
    
    float finalDist = abs(goalPos - dist_travelled);
    if(finalDist < abs(goalRadius)){finalDist = 0.0f;}
    
    return finalDist;
}
