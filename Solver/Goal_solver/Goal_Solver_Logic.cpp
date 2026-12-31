//
//  Goal_Solver_Logic.cpp
//  Amethyne
//
//  Created by RexTheDino on 12/22/26.
//

#include <stdio.h>
#include "Goal_solver_Header.h"
#include <symengine/derivative.h>
#include <symengine/symbol.h>
#include "Equation_Form_Converter.hpp"

using namespace SymEngine;


bool gradientStepper::wasStepEffective(double oldFuncVal, double newFuncVal, std::vector<double> oldGradient, std::vector<double> newGradient){
        
    double gradientDotProduct = gradientStepperDetail::computeDotProductOfGradients(oldGradient, newGradient);
    
    //if gradients uphill AND newVal > oldVal, step effective, else it isnt.
    //reversed the greater than to less than logic for descending.
    if(typeOfGoal == goalType::ascending){
        return newFuncVal > oldFuncVal ? (gradientDotProduct > 0.0 ? true : false) : false;
    }else{
        return newFuncVal < oldFuncVal ? (gradientDotProduct > 0.0 ? true : false) : false;
    }
}

std::vector<double> gradientStepper::evalDiffedEqns(SymEngine::vec_basic diffedEqns, std::vector<double> ptsToEval){
    assert(diffedEqnsEvaluator.has_value());
    std::vector<double> outVec(diffedEqns.size());
    (*diffedEqnsEvaluator).first.call(outVec.data(), ptsToEval.data());
    return outVec;
}

double gradientStepper::evaluateGoalEqn(const SymEngine::RCP<const SymEngine::Basic> &goalEqn, std::vector<double> &ptsToEval){
    assert(goalEqnEvaluator.has_value());
    return (*goalEqnEvaluator).first.call(ptsToEval);
}


/*std::vector<std::pair<RCP<const Symbol>, RCP<const Basic>>> gradientStepper::returnSymbolsAndDiffedEqns(const RCP<const Basic>& eqnToDiff, const SymEngine::vec_basic& symbolOrder){
    
    std::vector<std::pair<RCP<const Symbol>, RCP<const Basic>>> returnVec;
    for(const auto& sym : symbolOrder){
        assert(is_a<Symbol>(*sym));
        RCP<const Symbol> derSymbol = rcp_static_cast<const Symbol>(sym);
        RCP<const Basic> derivative = diff(eqnToDiff, sym);
        std::pair<RCP<const Symbol>, RCP<const Basic>> pushBackPair(derSymbol, derivative);
        returnVec.emplace_back(pushBackPair);
    }
    
    return returnVec;
}*/

std::pair<SymEngine::LambdaRealDoubleVisitor, SymEngine::vec_basic> gradientStepper::initVisitorWithDiffedEqns(const SymEngine::RCP<const SymEngine::Basic>& goalEqnThatWasDiffed){
    
    assert(symAndInfVec.has_value());
    vec_basic vecOfDiffedEqns;
    vec_basic vecOfSymbols;
    for(const auto& symAndInf : *symAndInfVec){
        vecOfDiffedEqns.push_back(symAndInf.diffEqn);
        vecOfSymbols.push_back(symAndInf.symbol);
    }
    //vecOfSymbols has symbols in the same order as they were in diffed enqs
    LambdaRealDoubleVisitor visitor;
    visitor.init(vecOfSymbols, vecOfDiffedEqns);
    
    return std::make_pair(std::move(visitor), vecOfSymbols);
}

LambdaRealDoubleVisitor gradientStepper::initGoalEqnEvaluator(const SymEngine::vec_basic& orderOfSymbols){
    LambdaRealDoubleVisitor goalVisitor;
    goalVisitor.init(orderOfSymbols, *goalEqn);
    return goalVisitor;
}

void gradientStepper::updateStepSize(symbolsAndInfo& symAndInfo, double oldGradient, double newGradient, bool shrink){
    double newStepSize = symAndInfo.currentStepSize;
    if(!(oldGradient >= 0.0 == newGradient >= 0.0)){
        newStepSize *= -1.0f;//invert sign if gradient flipped.
    }
    if(shrink){
        newStepSize *= stepSizeShrinkRatio;
    }
    symAndInfo.currentStepSize = newStepSize;
}

double gradientStepper::executeStep(std::vector<symbolsAndInfo> &symbolsAndInfo, SymEngine::vec_basic& orderOfSymbols){
    
    struct symInfAndIndex{
        struct symbolsAndInfo* symInf;
        uint index;
        symInfAndIndex(struct symbolsAndInfo* symInf, uint index): symInf{symInf}, index{index}{}
    };
    auto returnSymInfAndIndex = [&](RCP<const Symbol> correspondingSym){
        auto symInfIter = std::find_if(symbolsAndInfo.begin(), symbolsAndInfo.end(), [&](auto derSymAndInf){return eq(*derSymAndInf.symbol, *correspondingSym);});
        return symInfAndIndex(&(*symInfIter), (uint)std::distance(symbolsAndInfo.begin(), symInfIter));
    };
    
    std::vector<double> oldGradient(orderOfSymbols.size());
    std::vector<double> oldEvaldPts(orderOfSymbols.size());
    vec_basic vecBasicOfDiffedEqns(orderOfSymbols.size());
    for(const auto& sym : orderOfSymbols){
        auto symInfNIndex = returnSymInfAndIndex(rcp_static_cast<const Symbol>(sym));
        
            oldEvaldPts[symInfNIndex.index] = symInfNIndex.symInf->currentVal;
            vecBasicOfDiffedEqns[symInfNIndex.index] = symInfNIndex.symInf->diffEqn;
    }
    double oldFuncVal = evaluateGoalEqn(goalEqn, oldEvaldPts);
    auto oldGradientResults = evalDiffedEqns(vecBasicOfDiffedEqns, oldEvaldPts);
    
    std::vector<double> newPtsToEval(orderOfSymbols.size());
    for(const auto& sym : orderOfSymbols){
        //doesnt actually update the step sizes in the permanently stored vec yet!
        auto symInfNIndex = returnSymInfAndIndex(rcp_static_cast<const Symbol>(sym));
        oldGradient[symInfNIndex.index] = oldGradientResults[symInfNIndex.index];
        
        double newStep = symInfNIndex.symInf->currentVal + symInfNIndex.symInf->currentStepSize;
        newPtsToEval[symInfNIndex.index] = newStep;
    }
    double newFuncVal = evaluateGoalEqn(goalEqn, newPtsToEval);
    auto newGradientResults = evalDiffedEqns(vecBasicOfDiffedEqns, newPtsToEval);
    
        std::vector<double> newGradient(orderOfSymbols.size());
    for(const auto& sym : orderOfSymbols){
        auto symInfNIndex = returnSymInfAndIndex(rcp_static_cast<const Symbol>(sym));
        newGradient[symInfNIndex.index] = newGradientResults[symInfNIndex.index];
    }
    
    bool stepIsEffective = wasStepEffective(oldFuncVal, newFuncVal, oldGradient, newGradient);
    if(!stepIsEffective){newGradient = oldGradient;}//revert-N-shrink if overshoot
        for(const auto& sym : orderOfSymbols){
            auto symInfNIndex = returnSymInfAndIndex(rcp_static_cast<const Symbol>(sym));
            symInfNIndex.symInf->currentVal = stepIsEffective ? newPtsToEval[symInfNIndex.index] : symInfNIndex.symInf->currentVal;
            updateStepSize(*(symInfNIndex.symInf), oldGradient[symInfNIndex.index], newGradient[symInfNIndex.index], !stepIsEffective);//dont shrink if step was effective.
        }
    
    return stepIsEffective ? newFuncVal : oldFuncVal;
}

gradientStepper::gradientStepper(SymEngine::RCP<const SymEngine::Basic> goalEqn, std::vector<gradientAscenderDatInitializer> startCoordsAndDomains, goalType typeOfGoal): goalEqn{goalEqn}, typeOfGoal(typeOfGoal){
    
    //*****************************************************
    //the source of truth for all further indexing of symbols!
    auto freedSymbols = free_symbols(*goalEqn);
    vec_basic symbolOrder;
    for(const auto& sym : freedSymbols){
        symbolOrder.push_back(sym);
    }
    //************************************************
    std::unordered_map<RCP<const Symbol>, gradientAscenderDatInitializer, RCPBasicHash, RCPBasicKeyEq> symToInitDatMap;
    for(const auto& coordsAndDomain : startCoordsAndDomains){
        symToInitDatMap[coordsAndDomain.derSymbol] = coordsAndDomain;
    }
    std::vector<symbolsAndInfo> symsAndInfos;
    std::vector<double> initPtsToEval;
    vec_basic vecBasicOfDiffedEqns;
    for(const auto& sym : symbolOrder){
        symbolsAndInfo outStruct;
        auto initDatIter = symToInitDatMap.find(rcp_static_cast<const Symbol>(sym));
        assert(initDatIter != symToInitDatMap.end());
        auto initDat = initDatIter->second;
        outStruct.currentVal = initDat.grevilleCoord;
        outStruct.symbol = sym;
        outStruct.diffEqn = diff(goalEqn, rcp_static_cast<const Symbol>(sym));
        auto& symDomain = initDat.domainOfSymbol;
        outStruct.currentStepSize = (symDomain.max - symDomain.min)*stepSizeAsRatioOfVarDomain;
        assert(outStruct.currentStepSize >= 0.0f);//range must be positive
        symsAndInfos.push_back(outStruct);
        
        vecBasicOfDiffedEqns.push_back(outStruct.diffEqn);
        initPtsToEval.push_back(outStruct.currentVal);
    }
    symAndInfVec = symsAndInfos;
    
    //initialize visitor that evaluates goal equation
    goalEqnEvaluator = std::make_pair(initGoalEqnEvaluator(symbolOrder), symbolOrder);
    //the one below uses stored diff eqns which is why need to fill symAndInfVec before this
    diffedEqnsEvaluator = std::make_pair((initVisitorWithDiffedEqns(goalEqn)).first, symbolOrder);
    std::vector<double> initDiffEqnsVals = evalDiffedEqns(vecBasicOfDiffedEqns, initPtsToEval);
    for(int u = 0; u < symAndInfVec->size(); u++){
        (*symAndInfVec)[u].currentDiffEqnVal = initDiffEqnsVals[u];
        if(typeOfGoal == goalType::ascending){
            if((*symAndInfVec)[u].currentDiffEqnVal < 0.0){
                (*symAndInfVec)[u].currentStepSize *= -1.0; //invert step size to account for direction
            }
        }else if(typeOfGoal == goalType::descending){
            if((*symAndInfVec)[u].currentDiffEqnVal > 0.0){
                (*symAndInfVec)[u].currentStepSize *= -1.0; //invert step size to account for direction
            }
        }
    }
}

double gradientStepper::executeGradientStepping(uint budget, double cutoffThresholdRatio){
    const double epsilon = 1e-11;
    assert(symAndInfVec.has_value());
    std::vector<double> initPts;
    vec_basic symbolOrderVec;
    for(const auto& symAndInf : *symAndInfVec){
        initPts.push_back(symAndInf.currentVal);
        symbolOrderVec.push_back(symAndInf.symbol);
    }
    double bestVal = evaluateGoalEqn(goalEqn, initPts);//initialized to current val
    if(std::abs(bestVal) < epsilon){bestVal = epsilon;}
    
    uint cutoffStreak = 0;//when it reaches numStepsReqForPrematureCutoff, func returns prematurely
    for(int g = 0; g < budget; g++){
        
        if(cutoffStreak >= numStepsReqForPrematureCutoff){
            return bestVal;
        }
        double updatedVal = executeStep(*symAndInfVec, symbolOrderVec);
        
        switch(typeOfGoal){
            case goalType::ascending:
                assert(cutoffThresholdRatio > 0.0);//must be positive improvement
                if((updatedVal - bestVal)/std::abs(bestVal) < cutoffThresholdRatio){
                    cutoffStreak++;
                }else{
                    bestVal = updatedVal;
                    if(std::abs(bestVal) < epsilon){bestVal = epsilon;}
                }
                break;
            case goalType::descending:
                assert(cutoffThresholdRatio < 0.0);//must be negative improvement
                //means not enough downward movement
                if((updatedVal - bestVal)/std::abs(bestVal) > cutoffThresholdRatio){
                    cutoffStreak++;
                }else{
                    bestVal = updatedVal;
                    if(std::abs(bestVal) < epsilon){bestVal = epsilon;}
                }
                break;
            default:
                throw std::invalid_argument("Goal type provided with an invalid value!");
                break;
        }
    }
    return bestVal;
}


