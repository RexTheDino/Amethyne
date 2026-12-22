//
//  Accelerate_Init_Logic.cpp
//  Amethyne
//
//  Created by AnshuDiya on 11/11/26.
//

#include "Accelerate_initialization_data.h"
#include <vector>

void calculate_SGELSD::primeTheCalculator(){status = calculate_SGELSD::STATUS::primed;}

void calculate_SGELSD::call_sgelsd(){
    assert(status == STATUS::primed);
    auto& coeffOut = *initDat.ptrToSingularValuesOutputVec; coeffOut.clear(); coeffOut.resize(std::min(initDat.numPts, initDat.numTerms));//std::vector<__CLPK_integer> pivotVec(initDat.numTerms, 0);
        __CLPK_integer ldb = std::max(initDat.numPts, initDat.numTerms);
        __CLPK_integer lda = initDat.numPts;
        initDat.lwork = -1;
        float workSize = 0.0f;
        __CLPK_integer iworkQuery = 0;
    
    assert(initDat.numPts > initDat.numTerms);
    //query work-vec size
    sgelsd_(&initDat.numPts, &initDat.numTerms, &initDat.numEqnsToSolve, initDat.ptrToRHSVec, &lda, initDat.ptrToLHSVec, &ldb, coeffOut.data(), initDat.epsilonThreshold, initDat.writeBackRankTo, &workSize, &initDat.lwork, &iworkQuery, &initDat.info);
            if(initDat.info != 0){throw std::runtime_error("SGELSY failed to initialize work-space!");}
    
    initDat.lwork = std::ceil(static_cast<__CLPK_integer>(workSize));
    std::vector<float> workVec(initDat.lwork);
    std::vector<__CLPK_integer> iwork(iworkQuery);
    
    //calculate stuff
    sgelsd_(&initDat.numPts, &initDat.numTerms, &initDat.numEqnsToSolve, initDat.ptrToRHSVec, &lda, initDat.ptrToLHSVec, &ldb, coeffOut.data(), initDat.epsilonThreshold, initDat.writeBackRankTo, workVec.data(), &initDat.lwork, iwork.data(), &initDat.info);
            if(initDat.info != 0){throw std::runtime_error("SGELSY failed to calculate coefficients!");}
}

std::vector<int> calculate_SGEQP3::returnIndependentTerms(std::vector<int> jpvtVec){
    assert(!jpvtVec.empty() && calculated);
    float cutoffDiagonalValue = std::abs(initDat.ptrToRHSVec[0] * jpvtDiagonalDropoffThresholdRatio);//sgeqp3 overwrites this slot with a diagonal value of the most alpha boi
    std::vector<int> resultVec; resultVec.reserve(jpvtVec.size());
    for(int i = 0; i < std::min(initDat.numPts, initDat.numTerms); i++){
        int indexToDereference = (initDat.numPts * i)+i;
        if(std::abs(initDat.ptrToRHSVec[indexToDereference]) > cutoffDiagonalValue){
            resultVec.push_back(jpvtVec[i]-1);//accounts for 1-based indexing here!
        }
    }
    return resultVec;
}

std::vector<int> calculate_SGEQP3::call_sgeqp3(){
    std::vector<__CLPK_integer> jpvt(initDat.numTerms, 0);
    std::vector<float> tau(std::min(initDat.numPts, initDat.numTerms));
    __CLPK_integer lda = initDat.numPts;
    initDat.lwork = -1;
    float workSize = 0.0f;
    
    sgeqp3_(&initDat.numPts, &initDat.numTerms, initDat.ptrToRHSVec, &lda, jpvt.data(), tau.data(), &workSize, &initDat.lwork, &initDat.info);
    
    initDat.lwork = static_cast<__CLPK_integer>(workSize);
    std::vector<float> scratchWork(initDat.lwork);
    
    sgeqp3_(&initDat.numPts, &initDat.numTerms, initDat.ptrToRHSVec, &lda, jpvt.data(), tau.data(), scratchWork.data(), &initDat.lwork, &initDat.info);
    calculated = true;
    return jpvt;
}

std::vector<int> calculate_SGEQP3::call_sgeqp3_and_return_independent_terms(){
    return returnIndependentTerms(call_sgeqp3());
}
