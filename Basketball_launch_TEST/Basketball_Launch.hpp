//
//  Basketball_Launch.hpp
//  Amethyne
//
//  Created by AnshuDiya on 11/22/26.
//

#pragma once

#include <cmath>

//max angle is 90 degrees. or pi/2. that means a domain of 0, 1.4.
class motionCalculation{
public:
    static float returnDistFromGoal(float angleShotAt, float initialVelocity, float goalPos, float goalRadius);
};

class basketballArena{
public:
    float goalPos;
    float goalRadius;
};

