//
//  Accelerate_initialization_data.h
//  Amethyne
//
//  Created by AnshuDiya on 11/10/26.
//

#pragma once

#include <Accelerate/Accelerate.h>

class calculate_SGELSD;

struct AccelInitDat{
    __CLPK_integer num_pts = -1, num_unknown_coeffs = -1, nrhs = -1, lead_dimension_x_vals = -1, lead_dimension_y_vals = -1, lwork = -1;
    __CLPK_integer info = -1;
};

struct SGELSD_GEQP3_INIT_DATA{
    friend class calculate_SGELSD;
    friend class calculate_SGEQP3;
private:
    __CLPK_integer lwork, info;
public:
    __CLPK_integer numPts, numTerms, numEqnsToSolve;
    float* ptrToLHSVec;float* ptrToRHSVec;std::vector<float>* ptrToSingularValuesOutputVec; float* epsilonThreshold;
    __CLPK_integer* writeBackRankTo;
};

class calculate_SGELSD{
    enum class STATUS{
        primed,
        unprimed
    }; STATUS status = STATUS::unprimed;
public:
    SGELSD_GEQP3_INIT_DATA initDat;//should be filled before below func is called!
    void primeTheCalculator();//called when all data has been filled
    void call_sgelsd();//checks if it has been primed
};

class calculate_SGEQP3{
    bool calculated = false;
    static constexpr const float jpvtDiagonalDropoffThresholdRatio = 1e-2f;
    
    //assumes calculations have already happened!
    std::vector<int> returnIndependentTerms(std::vector<int> jpvtVec);//returns vector of terms/indexes that are independent. RETURNS ZERO-BASED!
    std::vector<int> call_sgeqp3();//returns JPVT (contains order of term indexes in terms of their independence)
public:
    SGELSD_GEQP3_INIT_DATA initDat;
    
    std::vector<int> call_sgeqp3_and_return_independent_terms();
};
