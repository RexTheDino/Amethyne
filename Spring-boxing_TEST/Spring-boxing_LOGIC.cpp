//
//  Spring-boxing_LOGIC.cpp
//  Amethyne
//
//  Created by RexTheDino on 12/23/26.
//

#include "Spring-boxing_LOGIC.hpp"
#include <random>
#include <symengine/expression.h>
#include <symengine/derivative.h>

//if things suddenly dont work uncheck premature return threshold!

//assumes t = 0
double springCalculationFuncs::calculateAmplitude(springInfo& springStats, double speed, double extensionLengthFromRest){
    double kineticEnergy = 0.5 * (speed * speed) * springStats.mass;
    double potentialEnergy = 0.5 * springStats.springConstant * (extensionLengthFromRest * extensionLengthFromRest);
    double mechanicalEnergy = kineticEnergy + potentialEnergy;
    
    double maxExtension = std::sqrt(((2 * mechanicalEnergy)/springStats.springConstant));
    return maxExtension;
}

double springCalculationFuncs::return_W(springInfo& springStats){
    return std::sqrt(springStats.springConstant / springStats.mass);
}

const double piOverTwo = 3.14159265358979/2.0;
const double twoPi = piOverTwo * 2.0;
const double pi = 3.14159265358979;
double springCalculationFuncs::returnPhaseAngle(double currentDisplacement, double currentVelocity, double w, double currentAmplitude){
    return std::atan2(-(currentVelocity/ (currentAmplitude * w)), currentDisplacement / currentAmplitude);
    //return std::acos2(currentAmplitude / currentDisplacement);
}

using namespace SymEngine;
springMetrics springCalculationFuncs::calculatePositionAndSpeed(springInfo& springStats, double initialSpeed, double initialDisplacement, double initialAmplitude, double elapsedTime){
    double w = return_W(springStats);
    double phaseAngle = returnPhaseAngle(initialDisplacement, initialSpeed, w, initialAmplitude);
    RCP<const Symbol> time = symbol("t");
    RCP<const Basic> exprForPosition = real_double(phaseAngle);//initialized to phase angle
    exprForPosition = add(exprForPosition, mul(time, real_double(w)));
    exprForPosition = SymEngine::cos(exprForPosition);
    exprForPosition = mul(exprForPosition, real_double(initialAmplitude));
    
    RCP<const Basic> velocityEqn = diff(exprForPosition, time);
    
    map_basic_basic subsMap;
    subsMap[time] = real_double(elapsedTime);
    
    springMetrics outStruct;
    outStruct.position = eval_double(*(exprForPosition->subs(subsMap)));
    outStruct.velocity = eval_double(*(velocityEqn->subs(subsMap)));
    //if -phaseAngle/w < elapsedTime, max disp. = amplitude.
    //if -phaseAngle/w > elapsedTime:
    //if double maxDispTime = -phaseAngle/w < 0, increment it by T until it is greater than 0
    //if vel < 0.0, maxDisp is at t = 0 = initialDisplacement
    //if vel > 0.0, maxDisp at at t = elapsedTime
    double period = twoPi/w;
    double maxDispTime = -phaseAngle/w;
    subsMap[time] = real_double(maxDispTime);
    while(maxDispTime < 0.0){
            maxDispTime += period;
    }
    if(elapsedTime >= maxDispTime){
        outStruct.maxDisplacement = initialAmplitude;
    }else{
        outStruct.maxDisplacement = std::max(initialDisplacement, outStruct.position);
    }
    return outStruct;
}

objectVelocities springCalculationFuncs::updateSpeed(double boxingGloveVelocity, double boxingGloveMass, double springVelocity, double springMass){
    
    double springFinalSpeed = ( (springMass - boxingGloveMass)*springVelocity + (2* (boxingGloveMass * boxingGloveVelocity)))/(boxingGloveMass + springMass);
    double boxingGloveFinalSpeed = ( (-springMass + boxingGloveMass)*boxingGloveVelocity + (2* (springMass * springVelocity)))/(boxingGloveMass + springMass);
    
    objectVelocities outStruct; outStruct.springVel = springFinalSpeed; outStruct.gloveVel = boxingGloveFinalSpeed;
    return outStruct;
}


springMetrics springSimulator::returnImpulseAffectedSpringData(objectVelocities &objectVels, double gloveMass, double initDisplacement, springInfo &springInf, double elapsedTime){
    
    double newSpringVel = (springCalculationFuncs::updateSpeed(objectVels.gloveVel, gloveMass, objectVels.springVel, springInf.mass)).springVel;
    double newAmplitude = springCalculationFuncs::calculateAmplitude(springInf, newSpringVel, initDisplacement);
    double new_W = springCalculationFuncs::return_W(springInf);
    
    return springCalculationFuncs::calculatePositionAndSpeed(springInf, newSpringVel, initDisplacement, newAmplitude, elapsedTime);
}

dataStruct springSimulator::generateSpringDat(double punchSpeed, double gloveMass, double springConst, double massOfSpring, int datSize){
    
    dataStruct returnStruct;
    
    springInfo springInf; springInf.mass = massOfSpring; springInf.springConstant = springConst;
    
    std::uniform_real_distribution timeGen(minTimeBetweenHits, maxTimeBetweenHits);
    for (int a = 0; a < datSize; a++) {
        double time = timeGen(Amethyne_rand);
        returnStruct.timeBetweenHits.push_back(time);
        
            double localMaxDisp = 0.0;
            double springPos = 0.0;
            double springVelocity = 0.0;
        for (int j = 0; j < numRoundsPerSlot; j++) {
                objectVelocities objectVels; objectVels.springVel = springVelocity; objectVels.gloveVel = punchSpeed;
                springMetrics results = returnImpulseAffectedSpringData(objectVels, gloveMass, springPos, springInf, time);
            springPos = results.position;
            springVelocity = results.velocity;
            
            localMaxDisp = results.maxDisplacement > localMaxDisp ? results.maxDisplacement : localMaxDisp;
        }
        
        returnStruct.maxDisplacement.push_back(localMaxDisp);
    }
    
    return returnStruct;
}
