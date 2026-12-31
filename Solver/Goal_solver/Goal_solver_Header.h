//
//  Goal_solver_Header.h
//  Amethyne
//
//  Created by RexTheDino on 12/21/26.
//

#pragma once
#include "Equation_Form_Converter.hpp"

struct GrevilleAbscessCoords;

namespace gradientStepperDetail{
    double computeDotProductOfGradients(std::vector<double> oldGradient, std::vector<double> newGradient);

}

//give it an equation along with a greville point and it will use gradient ascent to calculate the parameter

enum class orientation{
    positive,
    negative
};
enum class goalType{
    ascending,
    descending
};

struct gradientAscenderDatInitializer{
    SymEngine::RCP<const SymEngine::Symbol> derSymbol;
    float grevilleCoord;
    domain domainOfSymbol = domain(-69.420f, 69.420f);
};
struct symbolsAndInfo{
    SymEngine::RCP<const SymEngine::Basic> symbol;
    double currentVal;
    double currentStepSize;//also accounts for DIRECTION!
    SymEngine::RCP<const SymEngine::Basic> diffEqn;//diffed w/respect to this symbol
    double currentDiffEqnVal;
};
class gradientStepper{
    
private: //class fills these ones out on its own
    //symbol order can be reconstructed at any time by looking at the symbolsAndInfo vec
    std::optional<std::vector<symbolsAndInfo>> symAndInfVec;
    
    
    //below is probably useless now
    /*std::optional<std::vector<std::pair<SymEngine::RCP<const SymEngine::Symbol>, SymEngine::RCP<const SymEngine::Basic>>>> diffedEqns;*/
    /*std::optional<std::vector<std::pair<SymEngine::RCP<const SymEngine::Basic>, orientation>>> symsAndAscendingOrientation;*/ //needs to be adjusted after every succesful iteration!
    
    std::optional<std::pair<SymEngine::LambdaRealDoubleVisitor, SymEngine::vec_basic>> goalEqnEvaluator;//stores visitor that evals goal equation as well as symbol order init'd with
    std::optional<std::pair<SymEngine::LambdaRealDoubleVisitor, SymEngine::vec_basic>> diffedEqnsEvaluator;//stores visitor that evals diffed equations as well as symbol order init'd with
    
    bool wasStepEffective(double oldFuncVal, double newFuncVal, std::vector<double> oldGradient, std::vector<double> newGradient);//at this point old diffed/goal eqns have not been updated yet! asserts they arent equal.
    std::vector<double> evalDiffedEqns(SymEngine::vec_basic diffedEqns, std::vector<double> ptsToEval);
    double evaluateGoalEqn(const SymEngine::RCP<const SymEngine::Basic>& goalEqn, std::vector<double>& ptsToEval);//evaluates with currently stored params and outputs 'z' in z = ...
    
    //**
    //func below might now be useless
    //std::vector<std::pair<SymEngine::RCP<const SymEngine::Symbol>, SymEngine::RCP<const SymEngine::Basic>>> returnSymbolsAndDiffedEqns(const SymEngine::RCP<const SymEngine::Basic>& eqnToDiff, const SymEngine::vec_basic& symbolOrder);
    //**
    
    SymEngine::LambdaRealDoubleVisitor initGoalEqnEvaluator(const SymEngine::vec_basic& orderOfSymbols);
    std::pair<SymEngine::LambdaRealDoubleVisitor, SymEngine::vec_basic> initVisitorWithDiffedEqns(const SymEngine::RCP<const SymEngine::Basic>& goalEqnThatWasDiffed); //returns vec_basic of the order of symbols visitor was initialized with. uses stored diffedEqns.
    void updateStepSize(symbolsAndInfo& symAndInfo, double oldGradient, double newGradient, bool shrink);
    double executeStep(std::vector<symbolsAndInfo>& symbolsAndInfo, SymEngine::vec_basic& orderOfSymbols); //returns new function value
    
public:
    const float stepSizeAsRatioOfVarDomain = 0.005;//0.5% steps of the variable's domain will be taken
    const float stepSizeShrinkRatio = 0.5;//how much the step size should shrink by when point overshoots (either goes to a downward facing slope or steps to a lower point
    const uint numStepsReqForPrematureCutoff = 3;
    goalType typeOfGoal;
    
    SymEngine::RCP<const SymEngine::Basic> goalEqn;
    //std::vector<gradientAscenderDatInitializer> startCoordsAndDomains;
    
    gradientStepper(SymEngine::RCP<const SymEngine::Basic> goalEqn, std::vector<gradientAscenderDatInitializer> startCoordsAndDomains, goalType typeOfGoal);
    
    //budget is number of steps
    //cutoff threshold ratio is the percentage change threshold in average result value where it returns prematurely after executing at least 3 steps
    double executeGradientStepping(uint budget, double cutoffThresholdRatio);
};

