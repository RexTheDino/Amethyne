//
//  Relations_Header.h
//  Amethyne
//
//  Created by AnshuDiya on 11/1/26.
//

#pragma once


/*
#ifdef DOUBLE_COMPLEX
 #undef DOUBLE_COMPLEX
 #endif*/

/*#ifdef DOUBLE_COMPLEX
#error "DOUBLE_COMPLEX was already defined before Accelerate"
#endif*/

#include <iostream>
#include <array>
#include "Accelerate_initialization_data.h"
#include <vector>
#include <cmath>
#include <symengine/expression.h>
#include <span>
#include <concepts>
#include "Data_logs.hpp"
#include "symengine/visitor.h"
#include "symengine/eval.h"
#include "symengine/lambda_double.h"

struct dataLog;
struct domain;

const float rangeOfOutlierFilterIQR = 0.98f;


//#include "Initialization_Data_header.hpp"

template <typename vecType>
std::vector<vecType> returnCombinedVec(std::vector<vecType> vec1, std::vector<vecType> vec2){
    std::vector<vecType> returnVec = vec1;
    returnVec.reserve(returnVec.size() + vec2.size());
    returnVec.insert(returnVec.end(), vec2.begin(), vec2.end());
    return returnVec;
}

enum class RelationshipType: uint16_t{//enum stores the relationship between two equally spaced datasets
    linear = 5,
    quadratic = 6,
    cubic = 7,
    null = 8,
    sentinel = 67
};

struct Dataset{//contains a dataset (2 vars and their relation)
    private:
        uint16_t xTag;
        uint16_t yTag;
        RelationshipType relationBetweenVars;
    
    public:
    //IMPORTANT--TEST_SYNTH TAGS ARE NOT THE SAME AS REGULAR VAR TAGS!!! THE TAG PROVIDED TO DATASET MUST HAVE BEEN CONVERTED APPROPRIATELY!
        Dataset(uint16_t tagX, uint16_t tagY, RelationshipType derRelation);
    Dataset();//constructs with sentinel values.
        const uint16_t returnYtag() const;
        const uint16_t returnXtag() const;
        const RelationshipType returnRelation() const;
    
    bool operator==(const Dataset& rhs) const;
};

struct tagAndDat{
    uint32_t tag;//begin the great migration to uin32_t
    std::variant<std::span<const float>, std::span<const dataLog>> theDat;
};
//the reason symbolAndDat doesnt have a variant span inside it is cuz when its used its meant to point to data allocated within the calculateCoefficents functon itself which is assumed to have been converted to float for sgelsd_
struct symbolAndDat{
    SymEngine::RCP<const SymEngine::Symbol> theSymbol;
    std::span<float> spanOfDat;//non const so it can be modified in place.
    
    symbolAndDat() = default;
    symbolAndDat(SymEngine::RCP<const SymEngine::Basic> givenSymbol, std::span<float> datSpan);
};
struct symbolAndDenormalizationInfo{
    friend class denormer;
private:
    SymEngine::RCP<const SymEngine::Symbol> theSymbol;
    float range; float minVal;
public:
    symbolAndDenormalizationInfo(SymEngine::RCP<const SymEngine::Symbol> derSymbol, float derRange, float derMinVal);
};

//the formula for normalizing the data was (2.0f*(x - xMin)/xRange)-1.0f. to denormalize, in an expr where coefficient is 'c^u', do (((c +1.0f)*xRange/2.0f)+xMin)^u. do convert to y, let I be the fully denoramlized RHS. do ((I +1.0f)*yRange/2.0f)+yMin. this gives the final expresssion answer.
class denormer{
private:
    std::vector<symbolAndDenormalizationInfo> symAndDenormers;
public:
    float yMin = -69.420f;
    float yRange = -69.420f;
    SymEngine::RCP<const SymEngine::Basic> denorm(const SymEngine::RCP<const SymEngine::Basic>& resultExpr);
    denormer(std::vector<symbolAndDenormalizationInfo> calculatedDenormInfo, float calc_yMin, float calc_yRange);
};

//uses accelerate.sgels to actually construct a relationship
class Relation_Equation_Constructor{
    friend struct relationConstructionTester;
    
    static const int crossFoldRepetitions = 5;
    constexpr static const float crossFoldSize = 0.70f;//number of points per cross-fold test
    constexpr static const float singleTermMinRMSE = 0.5f;//this rmse is in place so that when test datasets are constructed and added to an equation, the very firstdataset tested will always go into the expression no matter what even if its RMSE is terrible in the previous setting. this is to ensure the RMSE isnt absolutely disgusting
    
    constexpr static const float rmseThreshold = 0.15f;
    constexpr static const float prematureReturnRMSE_threshold = 0.45f;//if rmse is greater than this even before cross validation prematurely return
    constexpr static const float perTermMinRMSE_reduction = 0.8f;//how much a single term should shrink the rmse at minimum when tested with adding that temr as a ratio.
    constexpr static const float minRankRatio = 0.6f;//minimum rank of result equation as a percentage of the number of terms
    constexpr static const float rejectionRankDeficiencyThreshold = 0.7f;//what rank deficiency ratio it will reject if it goes under this at the final step
    
    constexpr static const float immediateRemoveThresholdRMS_percent = 0.04f;//the threshold where a term with a super low rms % gets immediately categorized for validation checks.
    constexpr static const float RMSthresholdPercentForDeficiencyBasedFlagging = 0.185f;//the threshold percentage where a term gets flagged for potential validation checks based on its jpvt index.
    static const int pruningAlgorithmBudget = 20;//numTimes algoritthm can run over and over
    constexpr static const float minRMSEchangeAfterPruning = -0.08f;//how much the RMSE should change after pruning a specific subset of terms (could be just 1) in order for the new equation to be preserved as a ratio of the old rmse.
    
        inline static std::vector<float> matriceData;
            inline static std::vector<float> functionWork;//essentially scratch work
    
    static float returnRMSE(std::vector<symbolAndDat> xSymbolsAndDat, symbolAndDat ySymbolAndDat, const SymEngine::RCP<const SymEngine::Basic> &exprToEvaluate);
    
    class organization{
        static domain returnIQRMinMaxVals(std::variant<std::span<float>, std::span<dataLog>> spanOfDat, float range_as_Percentage);
    public:
        //probably broken
        static void sort_by_tag(bool ascending = true, bool sort_by_y_tag = true);//sorts Dataset(s) in ascending order by y/x-tag or descending if set to false
        
        static denormer normalizeDat(std::vector<symbolAndDat> LHS_datAndSymbols, symbolAndDat varBeingSolvedFor);//the varBeignSOlvedFor parameter is of same type as the first parameter-vec, only difference is it discerns what variable is actually being solved for a.k.a. the LHS/y-var
        
        static std::vector<std::pair<SymEngine::RCP<const SymEngine::Basic>, std::span<float>>> returnSpanForExprs(std::span<SymEngine::RCP<const SymEngine::Basic>> exprVec);
        
        //returns a pair of the start and end indexes of the data that has NOT been copied over and should be used for determining RMSE
        static std::pair<std::pair<int,int>,std::pair<int,int>> copyCrossfoldedDataToMatrice(std::span<const float> originalCopy, std::span<float> matriceToCopyTo, int strideSize, int numColumns, int crossfoldIteration);//iteration starts from 0
        
        static void resetSysOfEqnsAndMatriceWhenNoRelationsProvided(std::vector<Dataset> originalDatasets);
        
        //returns a pair containing a vector of the erased term's data as well as its expression. provide the index of the term in the system of equations vector.
        static std::pair<SymEngine::RCP<const SymEngine::Basic>, std::vector<float>> eraseTermDatFromMatriceAnd_SysEqnsAnd_ArgsVec(std::vector<SymEngine::RCP<const SymEngine::Basic>>& termVec, int indexOfTermToRemove, std::vector<float>& matriceDataVector);
        
    };
    struct sgels_data{
        
        const char trans = 'N';
        AccelInitDat acclDat;
        float* x_vals = nullptr; float* y_vals = nullptr;
            std::vector<float> work;
            std::vector<float>* call_sgels();
        sgels_data();//reserves space for vector
    };
    
private:
    inline static std::vector<SymEngine::RCP<const SymEngine::Basic>> systemOfEquations;//contains the system of equatons that could define a single variable's relations
    
    struct legendreExprs{
        const SymEngine::RCP<const SymEngine::Symbol> placeholder = SymEngine::symbol("u");//for legendre
        const SymEngine::RCP<const SymEngine::Basic> degreeZero = SymEngine::real_double(1.0f);
        const SymEngine::RCP<const SymEngine::Basic> degreeOne = placeholder;
        const SymEngine::RCP<const SymEngine::Basic> degreeTwo = div(sub(mul(SymEngine::pow(placeholder, SymEngine::real_double(2.0)), SymEngine::real_double(3.0)), SymEngine::real_double(1.0)), SymEngine::real_double(2.0));//1/2 (3u^2 -1)
        const SymEngine::RCP<const SymEngine::Basic> degreeThree = div(sub(mul(SymEngine::pow(placeholder, SymEngine::real_double(3.0)), SymEngine::real_double(5.0)), mul(placeholder, SymEngine::real_double(3.0))), SymEngine::real_double(2.0));
    };
    
    //if calculate coefficients is called such that there is no existing discovered equation for the y-tag variable and its asked to test each testDataset return true;
    static bool checkIf_noRelationsProvided(std::vector<Dataset>& dSetsProvided);
    
    
    
    
    //returns a symEngine expression vector containing all the different combos of the two variables given
    static SymEngine::vec_basic returnLegendreCombosForVarsAndAddDatToMatrice(uint32_t  tagOfVarOne, uint powOfVarOne, uint32_t tagOfVarTwo, uint powOfVarTwo, std::array<symbolAndDat, 2> correspondingSymsAndDat, uint degreeCap = 3);
    static SymEngine::vec_basic returnSingleTermLegendresAndAddDatToMatrice(uint32_t tagOfVar, uint32_t maxPowOfVar, symbolAndDat correspondingSymAndDat);
    
    static std::span<SymEngine::RCP<const SymEngine::Basic>> returnSysOfEqns(const std::span<Dataset> relatedDSETS, std::vector<symbolAndDat> correspondingDatAndSymbols);//given all the relations to a certain tag, return a system of equations with the relations included relating to that tag
    
    //to be called when calculate coefficients is testing the difference between expressions having added a few datasets. what this does is modify the matriceData to accomodate the additional datasets and return the modified expression
    static void addTestDatasetAndModifyExprVec(std::vector<Dataset> OG_datasets, Dataset testDataset, std::vector<SymEngine::RCP<const SymEngine::Basic>>& exprVecToModify, std::vector<symbolAndDat> correspondingDatAndSymbols);
            static void addVariableDataTo_SGELSY_matrice(uint16_t tagOfVar1, uint16_t powerOfVar1, uint16_t tagOfVar2, uint16_t powerOfVar2, const std::vector<symbolAndDat>& correspondingDatAndSymbols);//adds the data of the requested tags to the sgels matrice
public:
    //if the final expression is within the threshold RMSE, returns the expression, returns the prediction. else returns nothing.
    static SymEngine::RCP<const SymEngine::Basic> calculateCoefficients(unsigned int yTag);//return expression relating variable to all others
    
    //this is the one to be used for test synth validation since it does not expressly require the datasets to already be in cold sotrage
    static std::pair<std::optional<SymEngine::RCP<const SymEngine::Basic>>, std::vector<Dataset>> calculateCoefficients(std::vector<Dataset> dSetsRelatedToTag, std::vector<tagAndDat> tagsAndData, std::vector<Dataset> dSetsToTest);//return expression relating variable to all others
};

namespace {

    struct exprAndRMS{
        SymEngine::RCP<const SymEngine::Basic> expr;
        float RMS;
        exprAndRMS(const SymEngine::RCP<const SymEngine::Basic>& theExpr, float theRMS);
    };

    namespace eqnEvalHelpers{
    
        SymEngine::LambdaRealDoubleVisitor initLambdaVisitor(const std::vector<symbolAndDat>& symbolsAndDat, const SymEngine::RCP<const SymEngine::Basic>& exprToEval);
    
        //provide expression NOT ITS ARGUMENTS
    //returns pair of vector of per term rms and TOTAL RMS
        std::pair<std::vector<exprAndRMS>, float> returnPerTermAndTotalRMS(const SymEngine::RCP<const SymEngine::Basic>& exprToEval, std::vector<symbolAndDat>& symbolsAndData, std::vector<SymEngine::RCP<const SymEngine::Basic>> argsVec);
    
        
    
    }
}
