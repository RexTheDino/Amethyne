//
//  Relations_Logic.cpp
//  Amethyne
//
//  Created by AnshuDiya on 11/1/26.
//

#pragma once

#include "Relations_Header.hpp"

#include <numeric>
#include <algorithm>
#include "Symbolic_representation_logic.hpp"
#include "Var_Storage.hpp"
#include "Metadata.h"
#include "Data_logs.hpp"
#include "Nucleus.hpp"

using namespace std;



Dataset::Dataset(uint16_t tagX, uint16_t tagY, RelationshipType derRelation): xTag{tagX}, yTag{tagY}, relationBetweenVars{derRelation}{}

bool Dataset::operator==(const Dataset& rhs) const{
    return this->returnXtag() == rhs.returnXtag() && this->returnYtag() == rhs.returnYtag() && this->returnRelation() == rhs.returnRelation();
}

Dataset::Dataset(){xTag = 69; yTag = 69; relationBetweenVars = RelationshipType::sentinel;}

const uint16_t Dataset::returnYtag() const{return yTag;}

const uint16_t Dataset::returnXtag() const{return xTag;}

const RelationshipType Dataset::returnRelation() const{return relationBetweenVars;}


using namespace SymEngine;
symbolAndDat::symbolAndDat(SymEngine::RCP<const SymEngine::Basic> givenSymbol, std::span<float> datSpan){
    
    assert(is_a<Symbol>(*givenSymbol));
    auto decastedSymbol = rcp_static_cast<const Symbol>(givenSymbol);
    theSymbol = decastedSymbol;
    
    spanOfDat = datSpan;
}


symbolAndDenormalizationInfo::symbolAndDenormalizationInfo(SymEngine::RCP<const SymEngine::Symbol> derSymbol, float derRange, float derMinVal): range{derRange}, minVal{derMinVal}, theSymbol{derSymbol}{}


denormer::denormer(std::vector<symbolAndDenormalizationInfo> calculatedDenormInfo, float calc_yMin, float calc_yRange): yMin(calc_yMin), yRange(calc_yRange), symAndDenormers{calculatedDenormInfo}{}

RCP<const Basic> denormer::denorm(const SymEngine::RCP<const SymEngine::Basic> &resultExpr){
    assert(!symAndDenormers.empty()); assert((yMin != -69.420f)&&(yRange != -69.420f));
    RCP<const Basic> nonConstCopy = resultExpr;
    map_basic_basic denormalizers;
    for(const auto& symbolAndDenorm : symAndDenormers){
        auto& sym = symbolAndDenorm.theSymbol; //now need to sub in denormalization formula.
        RCP<const Basic> replacement = sub(sym, real_double(symbolAndDenorm.minVal));//mul(add(sym, real_double(1.0f)), real_double(symbolAndDenorm.range));
        replacement = div(replacement, real_double(symbolAndDenorm.range));//add(div(replacement, real_double(2.0f)), real_double(symbolAndDenorm.minVal));
        replacement = sub(mul(replacement, real_double(2.0f)), real_double(1.0f));//((2.0f*(val - min))/range) -1.0f was the normalization formula
        
        denormalizers[sym] = replacement;
    }
    nonConstCopy = nonConstCopy->subs(denormalizers);
    nonConstCopy = add(div(mul(add(nonConstCopy, real_double(1.0f)), real_double(yRange)), real_double(2.0f)), real_double(yMin));
    
    return nonConstCopy;
}

using namespace SymEngine;
//returns the root mean squared error for the given prediction equation and span of actual data
//in the x-sym and dat provide the data for the variables actually in the expression. in the y-sym and dat provide data for the variables that are
float Relation_Equation_Constructor::returnRMSE(std::vector<symbolAndDat> xSymbolsAndDat, symbolAndDat ySymbolAndDat, const SymEngine::RCP<const SymEngine::Basic> &exprToEvaluate){
    
    float residual = 0.0f;
    auto freedSymbols = SymEngine::free_symbols(*exprToEvaluate);
    map_basic_basic subs_map;
    int sizeOfDat = (int)ySymbolAndDat.spanOfDat.size();
    
    float meanOfY = 0.0f;
    float yVariance = 0.0f;
    for(const auto& dat : ySymbolAndDat.spanOfDat){meanOfY += dat;}         meanOfY /= sizeOfDat;
    for(const auto& dat : ySymbolAndDat.spanOfDat){yVariance += std::pow(dat - meanOfY, 2);} yVariance /= sizeOfDat;
    
    auto evaluator = eqnEvalHelpers::initLambdaVisitor(xSymbolsAndDat, exprToEvaluate);
    std::vector<double> infoPointVec(xSymbolsAndDat.size());
    
    for(int i = 0; i < sizeOfDat; i++){
        float observed_yVal = ySymbolAndDat.spanOfDat[i];
        for(int q = 0; q < xSymbolsAndDat.size(); q++){
            infoPointVec[q] = xSymbolsAndDat[q].spanOfDat[i];
        }
        float predictedVal = (float)evaluator.call(infoPointVec);
        float error = observed_yVal - predictedVal;
        residual += error * error;
    }
    
    
    residual /= sizeOfDat;
        
    float rSquared = 1.0f - (residual/yVariance);//for diagnostic purposes
    
    return sqrtf(residual);
}

bool Relation_Equation_Constructor::checkIf_noRelationsProvided(std::vector<Dataset> &dSetsProvided){
    if((dSetsProvided.size() == 1)&&(dSetsProvided[0].returnXtag() == dSetsProvided[0].returnYtag())){
        return true;
    }else{
        return false;
    }
}


domain Relation_Equation_Constructor::organization::returnIQRMinMaxVals(std::variant<std::span<float>, std::span<dataLog>> spanOfDat, float range_as_Percentage){
    
    assert((range_as_Percentage < 0.99f)&&(range_as_Percentage > 0.01f));//any higher or lower could cause resolution bugs
    
    if(std::holds_alternative<std::span<float>>(spanOfDat)){
        std::span<float> theSpanOfData = std::get<std::span<float>>(spanOfDat);
        std::vector<float> sortedData(theSpanOfData.size());
        std::copy(theSpanOfData.begin(), theSpanOfData.end(), sortedData.begin());
        
        std::sort(sortedData.begin(), sortedData.end());
        const int iqrMinIndex = int(sortedData.size()/(1.0f/(1.0f - range_as_Percentage)));
        const int iqrMaxIndex = int(sortedData.size()/(1.0f/range_as_Percentage));
        
        return domain(sortedData[iqrMinIndex], sortedData[iqrMaxIndex]);
    }else if(std::holds_alternative<std::span<dataLog>>(spanOfDat)){
        std::span<dataLog> theSpanOfData = std::get<std::span<dataLog>>(spanOfDat);
        std::vector<dataLog> sortedData(theSpanOfData.size());
        std::copy(theSpanOfData.begin(), theSpanOfData.end(), sortedData.begin());
        
        std::sort(sortedData.begin(), sortedData.end(), [](dataLog& dLog1, dataLog& dLog2){
            return dLog1.data < dLog2.data;
        });
        const int iqrMinIndex = int(sortedData.size()/(1.0f/(1.0f - range_as_Percentage)));
        const int iqrMaxIndex = int(sortedData.size()/(1.0f/range_as_Percentage));
        
        return domain(sortedData[iqrMinIndex].data, sortedData[iqrMaxIndex].data);
    }else{
        throw std::invalid_argument("Variant doesn't contain a valid data type!");
    }
}

denormer Relation_Equation_Constructor::organization::normalizeDat(std::vector<symbolAndDat> LHS_datAndSymbols, symbolAndDat varBeingSolvedFor){
    
    
    std::vector<symbolAndDenormalizationInfo> normalizationInfoVec;
    //denorm coeff =
    for(const auto& symAndDat : LHS_datAndSymbols){
        std::variant<std::span<float>, std::span<dataLog>> spanOfDat = symAndDat.spanOfDat;
        domain minMaxVals = returnIQRMinMaxVals(spanOfDat, rangeOfOutlierFilterIQR);//minMax vals of iqr of 95% of in between values
        auto range = minMaxVals.max - minMaxVals.min;
        range = range < 0.000001 ? 0.000001 : range;
            normalizationInfoVec.push_back(symbolAndDenormalizationInfo(symAndDat.theSymbol, range, minMaxVals.min));
        
        if(std::holds_alternative<std::span<float>>(spanOfDat)){
            auto& fltSpan = std::get<std::span<float>>(spanOfDat);
            for(auto& dat : fltSpan){
                float normalizedVal = (2.0f*(dat - minMaxVals.min)/range) -1.0f;
                if((dat < minMaxVals.min)||(dat > minMaxVals.min +1.0f*range)){dat = std::clamp(normalizedVal, -1.0f, 1.0f);}
                else{dat = normalizedVal;}//map to [-1, 1]
            }
        }else{
            auto dLogSpan = std::get<std::span<dataLog>>(spanOfDat);
            for(auto& log : dLogSpan){
                auto& dat = log.data;
                float normalizedVal = (2.0f*(dat - minMaxVals.min)/range) -1.0f;
                if((dat < minMaxVals.min)||(dat > minMaxVals.min +1.0f*range)){dat = std::clamp(normalizedVal, -1.0f, 1.0f);}
                else{dat = normalizedVal;}//map to [-1, 1]
            }
        }
        
    }
    domain minMaxValsOfVarBeingSolvedFor = returnIQRMinMaxVals(varBeingSolvedFor.spanOfDat, rangeOfOutlierFilterIQR);
    float range = minMaxValsOfVarBeingSolvedFor.max - minMaxValsOfVarBeingSolvedFor.min;
    float minOf_yVar = minMaxValsOfVarBeingSolvedFor.min;
    range = range < 0.000001 ? 0.000001 : range;
    
    //testing not clamping observations
    for(auto& dat : varBeingSolvedFor.spanOfDat){
        //hard clamping to [-1,1]
        float normalizedVal = (2.0f*(dat - minMaxValsOfVarBeingSolvedFor.min)/range) -1.0f;
        if((dat < minMaxValsOfVarBeingSolvedFor.min - range*0.5f)||(dat > minMaxValsOfVarBeingSolvedFor.min + range*1.5f)){dat = std::clamp(normalizedVal, -1.0f, 1.0f);}
        else{dat = normalizedVal;} //map to [-1, 1]
        //dat = (2.0f*(dat - minMaxValsOfVarBeingSolvedFor.min)/range) -1.0f;
    }
    
    
    return denormer(normalizationInfoVec, minOf_yVar, range);
}

using spanRetType = std::vector<std::pair<RCP<const Basic>, std::span<float>>>;
 spanRetType Relation_Equation_Constructor::organization::returnSpanForExprs(std::span<RCP<const Basic>> exprVec){
     assert(matriceData.size() % exprVec.size() == 0); auto stride = matriceData.size() / exprVec.size();
     spanRetType resultVec; int counter = 0;
        for(const auto& expr : exprVec){auto indexStartIter = matriceData.begin() + stride*counter;
             resultVec.push_back(make_pair(expr, span<float>(indexStartIter,indexStartIter + stride)));
            counter++;
         }
     return resultVec;
}

std::pair<std::pair<int,int>,std::pair<int,int>> Relation_Equation_Constructor::organization::copyCrossfoldedDataToMatrice(std::span<const float> originalCopy, std::span<float> matriceToCopyTo, int strideSize, int numColumns, int crossfoldIteration){
    assert(originalCopy.size() % numColumns == 0);
    
    //what follows below is the definition of useless overengineering.
    /*auto calculateFactorial = [](long numToCalculateFor) ->long {
        for(long i = numToCalculateFor-1; i > 0; i--){numToCalculateFor *= i;}
        return numToCalculateFor;
    };
    //the fraction represents an integer fraction of strideSize/originalColSize.
    auto StrideRatioAsIntFraction = ([&]()-> pair<int, int>{
        float epsilon = 0.0001; double decimalFraction = strideSize/originalColumnSize; float multiplier = 1;
        while((decimalFraction > (round(decimalFraction)+epsilon))||((decimalFraction < (round(decimalFraction)-epsilon)))){
            assert(multiplier < 100); multiplier++;
            decimalFraction = (strideSize/originalColumnSize)*multiplier;
        }
        int n = multiplier; int r = round(decimalFraction);
        return make_pair(r, n);
    }());
    int maxPermutations = ([&]()->int{
        //calculates n!/(n-r)! for maximum number of permutations of crossfolded points
        return int((calculateFactorial(StrideRatioAsIntFraction.second)/(calculateFactorial(StrideRatioAsIntFraction.second - StrideRatioAsIntFraction.first))));
    }());
    assert(crossfoldIteration <= maxPermutations);
    //end useless overengineering*/
    
    int originalStrideSize = (int)originalCopy.size()/numColumns;//stride size of copy with all data points
    pair<int, int> firstCopyIndexes;//crossFoldIteration to start from 0
    firstCopyIndexes.first = (strideSize*crossfoldIteration) % originalStrideSize;
    firstCopyIndexes.second = clamp(firstCopyIndexes.first+strideSize, 0, originalStrideSize);
    int firstSegLength = firstCopyIndexes.second - firstCopyIndexes.first;
    for(int i = 0; i < numColumns; i++){
        auto startIndexIter = originalCopy.begin() + firstCopyIndexes.first +(i*originalStrideSize);
        copy(startIndexIter, startIndexIter + firstSegLength, matriceToCopyTo.begin() + strideSize*i);
    }
    pair<int, int> secondCopyIndexes = make_pair(0, 0);
    if(firstSegLength < strideSize){
        secondCopyIndexes.second = abs(originalStrideSize - (firstCopyIndexes.first+strideSize));
        for(int i = 0; i < numColumns; i++){
            auto startIndexIter = originalCopy.begin() + secondCopyIndexes.first +(i*originalStrideSize);
            copy(startIndexIter, startIndexIter+secondCopyIndexes.second, matriceToCopyTo.begin()+ strideSize*i +(originalStrideSize - firstCopyIndexes.first));
        }
    }
    int uncopiedMemLength = originalStrideSize - strideSize;
    int uncopiedIndexStart = firstSegLength < strideSize ? firstCopyIndexes.first - uncopiedMemLength : max(firstCopyIndexes.first - uncopiedMemLength, 0);
    int uncopiedIndexEnd = firstCopyIndexes.first;
    std::pair<int, int> firstRetPair = make_pair(uncopiedIndexStart, uncopiedIndexEnd);
    std::pair<int, int> secondRetPair = make_pair(0, 0);
    if(uncopiedIndexEnd - uncopiedIndexStart < uncopiedMemLength){
        secondRetPair.first = originalStrideSize - (uncopiedMemLength - (uncopiedIndexEnd - uncopiedIndexStart));
        secondRetPair.second = originalStrideSize;
    }
    //half-open interval
    return make_pair(firstRetPair, secondRetPair);
}


vector<float>* Relation_Equation_Constructor::sgels_data::call_sgels(){
    float queryResult = 0.0f;
    char noTranspose = trans;
    sgels_(&noTranspose, &acclDat.num_pts, &acclDat.num_unknown_coeffs, &acclDat.nrhs, x_vals, &acclDat.lead_dimension_x_vals, y_vals, &acclDat.lead_dimension_y_vals, &queryResult, &acclDat.lwork, &acclDat.info);
    if(acclDat.info != 0){throw std::runtime_error("couldnt query size of wkspace!");}
    acclDat.lwork = static_cast<__CLPK_integer>(ceil(queryResult));
    work.resize(acclDat.lwork);
    sgels_(&noTranspose, &acclDat.num_pts, &acclDat.num_unknown_coeffs, &acclDat.nrhs, x_vals, &acclDat.lead_dimension_x_vals, y_vals, &acclDat.lead_dimension_y_vals, work.data(), &acclDat.lwork, &acclDat.info);
    return &work;
}

//the assumption is that the related datasets have the same y-tag! and that the variable being solved for already exists and is not a synthetic!
//the process is that even test synths should have at this point been assigned a tag and this func's parent func just decides wehter they should be appended or not.
//with dSetsToTest, how it works is the the function progressively adds each dataset to the system of equations and if it results in a considerable improvement in RMSE, then it keeps those new datasets. if not, it removes that equatoin.
std::pair<std::optional<SymEngine::RCP<const SymEngine::Basic>>, std::vector<Dataset>> Relation_Equation_Constructor::calculateCoefficients(std::vector<Dataset> dSetsRelatedToTag, std::vector<tagAndDat> tagsAndData, std::vector<Dataset> dSetsToTest){
    
    using namespace SymEngine;
    
    assert(!tagsAndData.empty());//if this function is called it shouldnt have been empty
    assert(!dSetsRelatedToTag.empty());
    std::vector<float> normalizedBaseVarDat;
    
    int yTagOfADset = dSetsRelatedToTag[0].returnYtag();
    for(const auto& dset : dSetsRelatedToTag){
        if(Nucleus.coldStorage.returnVarType_givenTag(dset.returnYtag()) == variableCategory::action){throw std::invalid_argument("Action variable cannot be related to anything!");}
        assert(dset.returnYtag() == yTagOfADset);
        yTagOfADset = dset.returnYtag();
    }
    
    auto iteratorToDataOfVarBeingSolvedFor = std::find_if(tagsAndData.begin(), tagsAndData.end(), [&](tagAndDat& tagAndDatStruct){
        return tagAndDatStruct.tag == yTagOfADset;
    });
    assert(iteratorToDataOfVarBeingSolvedFor != tagsAndData.end());
    tagAndDat infoForVarBeingSolvedFor = *iteratorToDataOfVarBeingSolvedFor;
    if(!checkIf_noRelationsProvided(dSetsRelatedToTag)){ tagsAndData.erase(iteratorToDataOfVarBeingSolvedFor);};
    
    auto symbolOfVarBeingSolvedFor = SymEngine::symbol(synthetic_parser::varNameReturn(infoForVarBeingSolvedFor.tag));
    std::vector<symbolAndDat> symAndDatVec; symAndDatVec.reserve(tagsAndData.size());
    uint32_t spaceForOneVar;
    normalizedBaseVarDat.resize(tagsAndData.size() * [&]()->uint32_t{ //all pieces of data supposed to be same size
        uint32_t sizeOfDat = std::visit([&](const auto& tAndDat)-> uint32_t{
            spaceForOneVar = (uint32_t)tAndDat.size();
            return spaceForOneVar;
        }, tagsAndData[0].theDat);
        return sizeOfDat;
    }());
    
    for(int q = 0; q < tagsAndData.size(); q++){
        auto& tagAndData = tagsAndData[q];
        auto varAllocStartIter = normalizedBaseVarDat.begin() + (q*spaceForOneVar);
        std::span<float> spaceAllocForVar(varAllocStartIter, spaceForOneVar);
        if(std::holds_alternative<std::span<const float>>(tagAndData.theDat)){
            auto& fltSpan = std::get<std::span<const float>>(tagAndData.theDat);
            std::copy(fltSpan.begin(), fltSpan.end(), spaceAllocForVar.begin());
        }else{
            auto& dLogSpan = std::get<std::span<const dataLog>>(tagAndData.theDat);
            std::transform(dLogSpan.begin(), dLogSpan.end(), spaceAllocForVar.begin(), [](const dataLog& dLog){return dLog.data;});
        }

        
        auto symbolOfTag = SymEngine::symbol(synthetic_parser::varNameReturn(tagAndData.tag));
        
        symAndDatVec.push_back(symbolAndDat(symbolOfTag, spaceAllocForVar));
    }
    std::vector<float> datOfVarBeingSolvedFor;
    if(std::holds_alternative<std::span<const float>>(infoForVarBeingSolvedFor.theDat)){
        auto& fltSpan = std::get<std::span<const float>>(infoForVarBeingSolvedFor.theDat);
        datOfVarBeingSolvedFor.resize(fltSpan.size());
        std::copy(fltSpan.begin(), fltSpan.end(), datOfVarBeingSolvedFor.begin());
    }else{
        auto& dLogSpan = std::get<std::span<const dataLog>>(infoForVarBeingSolvedFor.theDat);
        datOfVarBeingSolvedFor.resize(dLogSpan.size());
        std::transform(dLogSpan.begin(), dLogSpan.end(), datOfVarBeingSolvedFor.begin(), [](const dataLog& dLog){return dLog.data;});
    }
    symbolAndDat symAndDatOfVarBeingSolvedFor = symbolAndDat(symbolOfVarBeingSolvedFor, datOfVarBeingSolvedFor);
    //now all the data has been normalized!!!
    auto symANdDatOf_xAndY_vars = symAndDatVec; symANdDatOf_xAndY_vars.push_back(symAndDatOfVarBeingSolvedFor);
    denormer expressionDenormalizer = organization::normalizeDat(symAndDatVec, symAndDatOfVarBeingSolvedFor);
    
    calculate_SGELSD sgelsd_calc;
        auto& initDat = sgelsd_calc.initDat;
    auto systemOfEqns = returnSysOfEqns(dSetsRelatedToTag, symAndDatVec);
    std::vector<RCP<const Basic>> systemOfEqnsVecCopy = systemOfEquations;
    
        int calculatedRank;
        float rcond = 0.01f;
    initDat.numPts = RelationConstructionMetadata::points_per_var_eqn_construct_calculation_SGELSY;
    initDat.numTerms = (int)systemOfEquations.size();//the number of terms in the matrix
    initDat.writeBackRankTo = &calculatedRank;
    initDat.epsilonThreshold = &rcond;
    initDat.numEqnsToSolve = 1;//hardcoded, change later if needed
    
    std::vector<float> singularValues;
    initDat.ptrToSingularValuesOutputVec = &singularValues;
    
    std::string nameOfVarBeingSolvedFor = synthetic_parser::varNameReturn(yTagOfADset);
    //variable being solved for should already exist! what its being solved in terms of may not exist yet, beign a tester synthetic
    std::vector<float> resultsVec(datOfVarBeingSolvedFor.size()); std::copy(datOfVarBeingSolvedFor.begin(), datOfVarBeingSolvedFor.end(), resultsVec.begin());
    
    
    auto isThereIllegalValsInResultsVec = std::find_if(resultsVec.begin(), resultsVec.end(), [](float dat){return std::isnan(dat)||std::isinf(dat);});
    assert(isThereIllegalValsInResultsVec == resultsVec.end());
    std::vector<float> resultsVecCopy = resultsVec;
    std::vector<float> matriceCopy = matriceData;
    
    initDat.ptrToLHSVec = resultsVec.data();
    initDat.ptrToRHSVec = matriceData.data();
    
    sgelsd_calc.primeTheCalculator();
    sgelsd_calc.call_sgelsd();
    
    float accuracyScore = INFINITY;//higher == worse
    if(calculatedRank > 0 && std::abs(singularValues[calculatedRank-1]) > 0.001f){
        accuracyScore = singularValues[0]/singularValues[calculatedRank-1];
    }
    //std::cout << accuracyScore;
    
    std::vector<RCP<const Basic>> argsVec;
    RCP<const Basic> resultExpr = real_double(0.0f);
    for(int q = 0; q < initDat.numTerms; q++){
        RCP<const Basic> modifiedTerm = mul(systemOfEquations[q], real_double(resultsVec[q]));
        resultExpr = add(resultExpr, modifiedTerm);
        argsVec.push_back(modifiedTerm);
    }
    float root_mean_squared_error = returnRMSE(symAndDatVec, symAndDatOfVarBeingSolvedFor, resultExpr);
    if(checkIf_noRelationsProvided(dSetsRelatedToTag)){
        root_mean_squared_error = INFINITY;
        organization::resetSysOfEqnsAndMatriceWhenNoRelationsProvided(dSetsRelatedToTag);//resets matrix to only have 1.0's and sys of eqns to only contain the 1's
        matriceCopy = matriceData;
        argsVec.resize(1);//resize to only have the coefficient.
    }
    
    std::vector<float> testDsetDatStorageVec; testDsetDatStorageVec.reserve(RelationConstructionMetadata::points_per_var);
    std::vector<Dataset> dSetsThatClearTesting;
    for(int z = 0; z < dSetsToTest.size(); z++){
        systemOfEqnsVecCopy = systemOfEquations;
        RCP<const Basic> testExpr = real_double(0.0f);
        matriceData = matriceCopy;
        resultsVec = resultsVecCopy;
        int matriceOldEndIndex = (int)matriceData.size();
        addTestDatasetAndModifyExprVec(dSetsRelatedToTag, dSetsToTest[z], systemOfEqnsVecCopy, symAndDatVec); //should add expression to the end
        testDsetDatStorageVec.resize(matriceData.size() - matriceOldEndIndex);
        std::copy(matriceData.begin() + matriceOldEndIndex, matriceData.end(), testDsetDatStorageVec.begin());
        
        initDat.ptrToLHSVec = resultsVec.data();
        initDat.ptrToRHSVec = matriceData.data();
        initDat.numTerms = (int)systemOfEqnsVecCopy.size();//the number of terms in the matrix
        
        sgelsd_calc.primeTheCalculator();
        sgelsd_calc.call_sgelsd();
        
        std::vector<RCP<const Basic>> argsVecCandidate;
        for(int q = 0; q < initDat.numTerms; q++){
            RCP<const Basic> modifiedTerm = mul(systemOfEqnsVecCopy[q], real_double(resultsVec[q]));
            testExpr = add(testExpr, modifiedTerm);
            argsVecCandidate.push_back(modifiedTerm);
        }
        
        float test_root_mean_squared_error = returnRMSE(symAndDatVec, symAndDatOfVarBeingSolvedFor, testExpr);
        if(test_root_mean_squared_error < std::min(singleTermMinRMSE, root_mean_squared_error) * perTermMinRMSE_reduction && calculatedRank >= int(float(systemOfEqnsVecCopy.size()) * minRankRatio)){
            
            argsVec = argsVecCandidate;
            //if the expression with the tester dataset has a lower error than the one without add the test data to the matrix! also set the new rms to the rms of this eqn as well as the resultExpr to be returned as this one
            systemOfEquations = systemOfEqnsVecCopy;
            root_mean_squared_error = test_root_mean_squared_error;
            resultExpr = testExpr;
            matriceCopy.insert(matriceCopy.end(), testDsetDatStorageVec.begin(), testDsetDatStorageVec.end());
            dSetsThatClearTesting.push_back(dSetsToTest[z]);
        }else{
            systemOfEqnsVecCopy.clear();
        }
        testDsetDatStorageVec.clear();
        
    }
    matriceData = matriceCopy; resultsVec = resultsVecCopy;
    if(root_mean_squared_error > prematureReturnRMSE_threshold){return std::make_pair<std::optional<RCP<const Basic>>, std::vector<Dataset>>(std::nullopt, {});}
    
    float testRMSE = 0.0f;
    std::vector<std::vector<float>> untestedCrossFoldDatStorage;
    //doing +1 to accomodate the y-variable's utnested data as well!
    untestedCrossFoldDatStorage.assign(symAndDatVec.size()+1, std::vector<float>(spaceForOneVar));//all dat should be of same size
    //same as the original symAndDat vecs except their spans will be modified to only contain the data points corresponding to the cross-fold indexes!
    auto symAndDatVecCrossFoldData = symAndDatVec;
    auto symAndDatCrossFoldData_yVar = symAndDatOfVarBeingSolvedFor;
    symAndDatCrossFoldData_yVar.spanOfDat = span<float>(untestedCrossFoldDatStorage.back().end() - spaceForOneVar, untestedCrossFoldDatStorage.back().end());
    for(int y = 0; auto& symAndDat : symAndDatVecCrossFoldData){
        symAndDat.spanOfDat = span<float>(untestedCrossFoldDatStorage[y]);
        assert(symAndDatCrossFoldData_yVar.spanOfDat.size() == symAndDat.spanOfDat.size());
        y++;
    }
    
    auto testCrossfoldRMSE = [&](float& resultOut, std::vector<float> originalMatriceDatVec){
        
                    resultOut = 0.0f;//to protect against uninitialization.
                    //now that we have a single expression, need to test its reliability with cross-folding
                    for(int K = 0; K < crossFoldRepetitions; K++){
                        matriceData = originalMatriceDatVec;
                        resultsVec = resultsVecCopy;
                        
                        auto originalMatriceDat = span<float>(originalMatriceDatVec.begin(), originalMatriceDatVec.end());
                        auto matriceToCopyTo = span<float>(matriceData.begin(), matriceData.end());
                        int originalColumnSize = int(originalMatriceDatVec.size()/systemOfEquations.size());
                        int numColumns = (int)matriceData.size()/originalColumnSize;
                        assert(matriceData.size() % numColumns == 0);
                        assert(matriceData.size() % originalColumnSize == 0);
                        assert(abs(crossFoldSize) <= 1.0);
                        //crossFoldSize is a float ranging from 0.0-1.0
                        int strideSize = initDat.numPts = int((originalMatriceDatVec.size()/numColumns)*crossFoldSize);
                        assert(strideSize > 0 && strideSize <= originalMatriceDatVec.size()/numColumns);
                        
                        
                        auto untestedMemIndexes = organization::copyCrossfoldedDataToMatrice(originalMatriceDat, matriceToCopyTo, strideSize, numColumns, K);
                        organization::copyCrossfoldedDataToMatrice(span<float>(resultsVecCopy.begin(), resultsVecCopy.end()), span<float>(resultsVec.begin(), resultsVec.end()), strideSize, 1, K);
                        int sizeOfUntestedMem = (untestedMemIndexes.first.second - untestedMemIndexes.first.first) + (untestedMemIndexes.second.second - untestedMemIndexes.second.first);
                        
                        using crossFoldCopyInf = std::pair<std::pair<int,int>,std::pair<int,int>>;
                        auto copyUntestedCFoldDat = [&](span<float> originalDat, span<float>& copyToSpan){
                            copyToSpan = span<float>(copyToSpan.begin(), sizeOfUntestedMem);
                            copy(originalDat.begin()+untestedMemIndexes.first.first, originalDat.begin()+untestedMemIndexes.first.second, copyToSpan.begin());
                            copy(originalDat.begin()+untestedMemIndexes.second.first, originalDat.begin()+untestedMemIndexes.second.second, copyToSpan.begin() + (untestedMemIndexes.first.second - untestedMemIndexes.first.first));
                        };
                        
                        for(int b = 0; b < untestedCrossFoldDatStorage.size(); b++){
                            if(b < untestedCrossFoldDatStorage.size() -1){
                                copyUntestedCFoldDat(symAndDatVec[b].spanOfDat, symAndDatVecCrossFoldData[b].spanOfDat);
                            }else{
                                copyUntestedCFoldDat(symAndDatOfVarBeingSolvedFor.spanOfDat, symAndDatCrossFoldData_yVar.spanOfDat);
                            }
                        }
                        initDat.ptrToLHSVec = resultsVec.data();
                        initDat.ptrToRHSVec = matriceData.data();
                        initDat.numTerms = (int)systemOfEquations.size();
                        sgelsd_calc.primeTheCalculator();
                        sgelsd_calc.call_sgelsd();
                        RCP<const Basic> cvTestExpr = real_double(0.0);
                        for(int q = 0; q < initDat.numTerms; q++){
                            RCP<const Basic> modifiedTerm = mul(systemOfEquations[q], real_double(resultsVec[q]));
                            cvTestExpr = add(cvTestExpr, modifiedTerm);
                        }
                        //adds RMSE of the untested data aka tests predictive power of generated equations
                        resultOut += returnRMSE(symAndDatVecCrossFoldData, symAndDatCrossFoldData_yVar, cvTestExpr);
                    }
                    resultOut /= crossFoldRepetitions;
    };
    testCrossfoldRMSE(testRMSE, matriceCopy);//modifies testRMSE in place.
    
    auto shallowResetLAPACKinitDatmatriceData = [&](){matriceData = matriceCopy;
                                                    resultsVec = resultsVecCopy;
                                                    initDat.ptrToRHSVec = matriceData.data();
                                                    initDat.ptrToLHSVec = resultsVec.data();
                                                    initDat.numTerms = (int)systemOfEquations.size();
                                                    initDat.numPts = RelationConstructionMetadata::points_per_var_eqn_construct_calculation_SGELSY;
                                                                                                    };
    auto returnArgsVecIterOfExpr = [&](const SymEngine::RCP<const SymEngine::Basic> expr, std::vector<RCP<const Basic>>& argsVec){
        return std::find_if(argsVec.begin(), argsVec.end(), [&](auto derExpr){
            return SymEngine::eq(*derExpr, *expr);
        });
    };
    //finds a term that is not completely independent. if all are independent returns null optional
    auto returnDeficientTerms = [&](const std::vector<int>& independentTerms)->std::optional<std::vector<int>>{
        std::vector<int> result; result.reserve(systemOfEquations.size());
        for(int i = 1; i < systemOfEquations.size(); i++){
            if(std::find(independentTerms.begin(), independentTerms.end(), i) == independentTerms.end()){
                result.push_back(i);
            }
        }
        if(result.empty()){return std::nullopt;}else{return std::make_optional(result);}
    };
    
    using deletedTermInfType = std::vector<std::pair<SymEngine::RCP<const SymEngine::Basic>, std::vector<float>>>;
    auto testTermsValididty = [&](const std::vector<int>& termsToTest, std::vector<RCP<const Basic>>& argsVec){ //argsVec is justa  vector of each arg of the resulExpr
        shallowResetLAPACKinitDatmatriceData();
        if(termsToTest.empty()){return;}
        deletedTermInfType deletedTermInfo;
        auto argsVecOriginalCopy = argsVec;//copying before items potentially removed.
        auto sysEqnsVecOriginalCopy = systemOfEquations;//both systemOfEquations and argsVec are updated in the erasure step!
        for(const auto& termEraseIndex : termsToTest){
            //deletes equation from sysEqns index and matrix and returns deleted info to push back.
            deletedTermInfo.push_back(organization::eraseTermDatFromMatriceAnd_SysEqnsAnd_ArgsVec(argsVec, termEraseIndex, matriceData));
        }
        //at this point, there are THREE copies of matriceData! matriceCopy is the copy before any terms were removed in this loop, erasedDataModifiedMatrix is the copy made before sgelsd overwrites matriceData/resultsVec, and matriceData--what is fed to sgelsd_-- will be overwr.
        std::vector<float> erasedDataModifiedMatrix = matriceData;
        initDat.numTerms = (int)argsVec.size();
        sgelsd_calc.primeTheCalculator();
        sgelsd_calc.call_sgelsd();
        RCP<const Basic> testExpression = real_double(0.0);
        std::vector<RCP<const Basic>> argsVecCandidate;
        for(int q = 0; q < initDat.numTerms; q++){
            RCP<const Basic> modifiedTerm = mul(systemOfEquations[q], real_double(resultsVec[q]));//unmodified sysEqns vec here contains the base legendre exprs!
            testExpression = add(testExpression, modifiedTerm);
            argsVecCandidate.push_back(modifiedTerm);
        }
        //adds RMSE of the untested data aka tests predictive power of generated equations
        float newCrossfoldRMSE = 0.0f; testCrossfoldRMSE(newCrossfoldRMSE, erasedDataModifiedMatrix);
        float RMSEchange = ((newCrossfoldRMSE - testRMSE)/testRMSE);
        static_assert(minRMSEchangeAfterPruning < 0.0f, "RMSE CHANGE % CONDN MUST BE NEGATIVE!");
        //LESSER THAN SIGN IS IMPORTANT SINCE PERCENTAGE SHOULD BE NEGATIVE IF IMPROVEMENT MADE!
        if(RMSEchange <= minRMSEchangeAfterPruning){
            matriceCopy = matriceData = erasedDataModifiedMatrix;
            resultExpr = testExpression;
            argsVec = argsVecCandidate;
            testRMSE = newCrossfoldRMSE;
        }else{
            systemOfEquations = sysEqnsVecOriginalCopy;
            argsVec = argsVecOriginalCopy;
        }
        shallowResetLAPACKinitDatmatriceData();
    };
    volatile int prePruningSysEqnsSize = systemOfEquations.size();
    volatile float prePruningTestRMSE = testRMSE;
    // [&](auto& vecToFill){for(auto& expr : resultExpr->get_args()){vecToFill.push_back(expr);}}(argsVec);
    for(int w = 0; w < pruningAlgorithmBudget; w++){
        assert(argsVec.size() == systemOfEquations.size());
                                                            using testExprSetType = std::unordered_set<RCP<const Basic>, RCPBasicHash, RCPBasicKeyEq>;
        testExprSetType expressionsBeingTested;
        auto isExprBeingTested = [&](const RCP<const Basic>& expr){
            return expressionsBeingTested.find(expr) != expressionsBeingTested.end();
        };
        std::vector<int> termsToTest; std::vector<RCP<const Basic>> grayZoneRMStermExprs;
        shallowResetLAPACKinitDatmatriceData();
        calculate_SGEQP3 pivotedQrCalc; pivotedQrCalc.initDat = initDat;//important! need to copy previous metadata over!
        //non-deficient terms sorted by their index in systemOfEquations
        auto independentTerms = pivotedQrCalc.call_sgeqp3_and_return_independent_terms();
        std::sort(independentTerms.begin(), independentTerms.end());
        auto termAndTotalRMS = eqnEvalHelpers::returnPerTermAndTotalRMS(resultExpr, symAndDatVec, argsVec);
            shallowResetLAPACKinitDatmatriceData();
        auto independentTermsExprVec = [&](){
            std::vector<RCP<const Basic>> resultVec;
            for(const auto& independentTerm : independentTerms){
                resultVec.push_back(argsVec[independentTerm]);
            }
            return resultVec;
        };
        auto deficientTerms = returnDeficientTerms(independentTerms);
        
        
        auto returnTermIndexInVec = [&](const RCP<const Basic>& expr, std::vector<SymEngine::RCP<const SymEngine::Basic>>& vecToSearch){
            auto iterOfExprInSysEqns = returnArgsVecIterOfExpr(expr, vecToSearch);
            assert(iterOfExprInSysEqns != vecToSearch.end());
            return (int)std::distance(vecToSearch.begin(), iterOfExprInSysEqns);
        };
        
        //begin by testing rank deficient terms. if none exist, move on to RMS-based testing.
        if(deficientTerms.has_value()){
            std::sort(deficientTerms->begin(), deficientTerms->end());
            for(const auto& defTerm : *deficientTerms){
                if(defTerm > 0){
                    termsToTest.push_back(defTerm);
                    expressionsBeingTested.insert(argsVec[defTerm]);
                }
            }
        }
        std::vector<RCP<const Basic>> termsToTestExprs;
        for(const auto& exprAndRMS : termAndTotalRMS.first){ //should not add duplicate terms from jpvt deficiency checks.
            if(!is_a_Number(*exprAndRMS.expr) && exprAndRMS.RMS <= RMSthresholdPercentForDeficiencyBasedFlagging*termAndTotalRMS.second && !isExprBeingTested(exprAndRMS.expr)){
                if(exprAndRMS.RMS <= immediateRemoveThresholdRMS_percent*termAndTotalRMS.second){
                    termsToTest.push_back(returnTermIndexInVec(exprAndRMS.expr, argsVec));
                    termsToTestExprs.push_back(exprAndRMS.expr);
                }else{ //add gray-zone term (low rms, but independent) when expression hasnt already been added to testVec (would imply its part of the independent terms
                    int indexInArgsVec = returnTermIndexInVec(exprAndRMS.expr, argsVec);
                    if(indexInArgsVec == 0){continue;}
                    grayZoneRMStermExprs.push_back(systemOfEquations[indexInArgsVec]);
                }
            }
        }
        assert(std::find(termsToTest.begin(), termsToTest.end(), 0) == termsToTest.end());//make sure index 0 is never tested!
        std::sort(termsToTest.rbegin(), termsToTest.rend());//sorts in DESCENDING order to prevent index changes!
        assert(std::adjacent_find(termsToTest.begin(), termsToTest.end()) == termsToTest.end());//assert every term so far is unique!
        if(termsToTest.empty() && grayZoneRMStermExprs.empty()){break;}//if no furthr improvements can be made, break from loop.
        
        testTermsValididty(termsToTest, argsVec); //also modifies resultExpr
        
        assert(argsVec.size() == systemOfEquations.size());
        for(const auto& grayZoneTerm : grayZoneRMStermExprs){
            assert(std::find_if(termsToTestExprs.begin(), termsToTestExprs.end(), [&](auto& expr){
                return SymEngine::eq(*expr, *grayZoneTerm);
            }) == termsToTestExprs.end()); //make sure no duplicates between grey zone and testExprs
            int indexToTest = returnTermIndexInVec(grayZoneTerm, systemOfEquations);
            assert(indexToTest > 0 && indexToTest < systemOfEquations.size());
            testTermsValididty({indexToTest}, argsVec); //auto removes terms that it determines should be removed
            assert(argsVec.size() == systemOfEquations.size());
        }
    }
    root_mean_squared_error = returnRMSE(symAndDatVec, symAndDatOfVarBeingSolvedFor, resultExpr); //updatign this
    testCrossfoldRMSE(testRMSE, matriceCopy);
    
    auto symbols = free_symbols(*resultExpr);
    if(systemOfEquations.size() < prePruningSysEqnsSize && testRMSE < prePruningTestRMSE && testRMSE < 0.45f && root_mean_squared_error < 0.35f){
        std::cout << "\nRMSE: " << root_mean_squared_error;
        std::cout << "\nC-fold RMSE: " << testRMSE;
        std::cout.flush();
    }
    std::erase_if(dSetsThatClearTesting, [&](Dataset& dSetToClear){
        //if the dset was a dset that was removed by the pruning algorithm, then remove it from the result dsets.
        return symbols.find(symbol(synthetic_parser::varNameReturn(dSetToClear.returnXtag()))) == symbols.end();
    });
    
    
    auto args = resultExpr->get_args();
    //for(const auto& arg : args){std::cout << arg->__str__() << "\n";} std::cout.flush();
    if(testRMSE < 0.15f && root_mean_squared_error < 0.20f){
        std::cout << "\nLOW TEST RMSE!! T_RMSE: ";std::cout << testRMSE << "RMSE: " << root_mean_squared_error; std::cout << "EQUATION: ";
        std::cout << SymEngine::expand(resultExpr)->__str__();
    }
    
    if(calculatedRank > systemOfEquations.size() * rejectionRankDeficiencyThreshold && testRMSE <= rmseThreshold){
        //update denormalizer to take care of test datasets as well!!!
        resultExpr = expressionDenormalizer.denorm(resultExpr);
        
        matriceData.clear();//super important
        auto args = resultExpr->get_args();
        resultExpr = SymEngine::expand(resultExpr);
        return std::make_pair(resultExpr, dSetsThatClearTesting);
    }else{
        std::cout << "\nFailed T_RMSE: " << testRMSE <<"\nFailed RMSE: " << root_mean_squared_error << "\n";
        return std::make_pair<std::optional<RCP<const Basic>>, std::vector<Dataset>>(std::nullopt, {});
    }
}

//just a wrapper around the function above for the express purpose of calcualting ocefficients for already existing data
SymEngine::RCP<const SymEngine::Basic> Relation_Equation_Constructor::calculateCoefficients(unsigned int yTag){
    if(Nucleus.coldStorage.returnVarType_givenTag(yTag) == variableCategory::action){throw std::invalid_argument("Action variable cannot be related to anything!");}

    std::span<Dataset> relatedDatasets = Nucleus.coldStorage.returnDatasets_relatedTo_tag(yTag);//Nucleus.testingGround.return_req_relationTag_related_datasets(yTag);//modify later to request tags from cold storage
    if(relatedDatasets.size() <= 0){SymEngine::RCP<const SymEngine::Basic> nullexpr; return nullexpr;}
    std::vector<tagAndDat> argVec;
    for(const auto& dSet : relatedDatasets){
        tagAndDat tagAndDatInf; tagAndDatInf.tag = dSet.returnXtag();
        tagAndDatInf.theDat = Nucleus.logsManager.returnDataOfRequestedTracker(synthetic_parser::varNameReturn(tagAndDatInf.tag));
        argVec.push_back(tagAndDatInf);
    }
    tagAndDat yTagAndDatInf; yTagAndDatInf.tag = yTag;
    yTagAndDatInf.theDat = Nucleus.logsManager.returnDataOfRequestedTracker(synthetic_parser::varNameReturn(yTagAndDatInf.tag));
    
    std::vector<Dataset> theRelatedDSets(relatedDatasets.size()); std::copy(relatedDatasets.begin(), relatedDatasets.end(), theRelatedDSets.begin());
    return calculateCoefficients(theRelatedDSets, argVec, {}).first.value();//throws expression if supposedly previously greenlighted expression doesnt pass rmse requirements.
}

using namespace std;

//a system of equations ofr all the variables related to a single variable since all y-tags in dsets are supposed to be the same. only x-tags differ
                

//need to add a new function based on this one that given a pair of variables figures out and adds all the legendre polynomial versions of those 2 variables to the matrice! this function will then sue that one.

//the symAndDat vec in here is supposed to be supplied as the data corresponding to the staging vector in calculate coefficients holding the nromalized per-variable date
span<SymEngine::RCP<const SymEngine::Basic>> Relation_Equation_Constructor::returnSysOfEqns(const std::span<Dataset> relatedDSETS, std::vector<symbolAndDat> correspondingDatAndSymbols){
    systemOfEquations.clear();
    std::vector<std::pair<RCP<const Basic>, std::span<float>>> correspondingMatriceSpans;
    
    RCP<const Basic> constTerm = real_double(1.0f);
    systemOfEquations.push_back(constTerm);
    addVariableDataTo_SGELSY_matrice(0, 0, 0, 0, {});
    
    using namespace SymEngine;
    for(int b = 0; b < (relatedDSETS.size() <= 8 ? relatedDSETS.size() : 8); b++){//if more than 8 dsets just choose first eight
        int numTimesToRunBasedOnPow;
        switch (relatedDSETS[b].returnRelation()) {
            case RelationshipType::linear:
                numTimesToRunBasedOnPow = 1;
                break;
            case RelationshipType::quadratic:
                numTimesToRunBasedOnPow = 2;
                break;
            case RelationshipType::cubic:
                numTimesToRunBasedOnPow = 3;
                break;
                
            default:
                throw std::runtime_error("Relation_constructor asked to consturct an equation between variables that do NOT share a relaionship!");
                break;
        }
        RCP<const Basic> dominantVariable = symbol(synthetic_parser::varNameReturn(relatedDSETS[b].returnXtag()));
        uint32_t dominantTag = relatedDSETS[b].returnXtag();
        //shouldnt be null, should exist in the given dat and symbols
        auto symAndDatCorrespondingToDominant = *(std::find_if(correspondingDatAndSymbols.begin(), correspondingDatAndSymbols.end(), [&](auto symAndDat){
            return SymEngine::eq(*symAndDat.theSymbol, *dominantVariable);
        }));
        
        for(int h = b+1; h < (relatedDSETS.size() <= 8 ? relatedDSETS.size() : 8); h++){
            RCP<const Basic> twoTermPair = integer(0);//all the combinations of powers between two terms
            RCP<const Basic> nonDominantVariable = symbol(synthetic_parser::varNameReturn(relatedDSETS[h].returnXtag()));//all y-tags in the datasets should be the same
            
            int maxDegreeOfNonDominant;
            switch (relatedDSETS[h].returnRelation()) {
                case RelationshipType::linear:
                    maxDegreeOfNonDominant = 1;
                    break;
                case RelationshipType::quadratic:
                    maxDegreeOfNonDominant = 2;
                    break;
                case RelationshipType::cubic:
                    maxDegreeOfNonDominant = 3;
                    break;
                    
                default:
                    throw std::runtime_error("Relation_constructor asked to consturct an equation between variables that do NOT share a relaionship!");
                    break;
            }
            uint32_t nonDominantTag = relatedDSETS[h].returnXtag();
            auto legendreCombos = returnLegendreCombosForVarsAndAddDatToMatrice(dominantTag, numTimesToRunBasedOnPow, nonDominantTag, maxDegreeOfNonDominant, {correspondingDatAndSymbols[0], correspondingDatAndSymbols[1]});
            for(const auto& combo : legendreCombos){systemOfEquations.push_back(combo);}
        }
            
        //append every single term legendre combo for all the variables.
        vec_basic singleVarLegendres = returnSingleTermLegendresAndAddDatToMatrice(dominantTag, numTimesToRunBasedOnPow, symAndDatCorrespondingToDominant);
        for(const auto& singleVarLegendre : singleVarLegendres){systemOfEquations.push_back(singleVarLegendre);}
            
    }
    std::span<RCP<const Basic>> sysEqns(systemOfEquations.begin(), systemOfEquations.end());
    return sysEqns;
}

void Relation_Equation_Constructor::organization::resetSysOfEqnsAndMatriceWhenNoRelationsProvided(std::vector<Dataset> originalDatasets){
    if(checkIf_noRelationsProvided(originalDatasets)){
        systemOfEquations.clear();
        RCP<const Basic> constTerm = real_double(1.0f);
        systemOfEquations.push_back(constTerm);
        matriceData.clear();//reset for it to only contain cosntant term
        addVariableDataTo_SGELSY_matrice(0, 0, 0, 0, {});
    }
}

std::pair<SymEngine::RCP<const SymEngine::Basic>, std::vector<float>> Relation_Equation_Constructor::organization::eraseTermDatFromMatriceAnd_SysEqnsAnd_ArgsVec(std::vector<SymEngine::RCP<const SymEngine::Basic>>& termVec, int indexOfTermToRemove, std::vector<float>& matriceDataVector){
    int ptsPerVar = RelationConstructionMetadata::points_per_var_eqn_construct_calculation_SGELSY;
    assert(indexOfTermToRemove > 0 && indexOfTermToRemove < termVec.size() && ptsPerVar == RelationConstructionMetadata::points_per_var);
    assert(matriceData.size() >= ptsPerVar * termVec.size());
    auto erasedDataStart = matriceDataVector.begin() + (ptsPerVar * indexOfTermToRemove);
    std::vector<float> erasedDatCopy(erasedDataStart, erasedDataStart + ptsPerVar);
    matriceDataVector.erase(erasedDataStart, erasedDataStart + ptsPerVar);
    
    auto exprToRemove = termVec[indexOfTermToRemove];
    termVec.erase(termVec.begin() + indexOfTermToRemove);//what is being done is both the vec containing the sgelsd_ updated args as well as the legendre base args are changed!
    systemOfEquations.erase(systemOfEquations.begin() + indexOfTermToRemove);
    
    return std::make_pair(exprToRemove, erasedDatCopy);
}

exprAndRMS::exprAndRMS(const SymEngine::RCP<const SymEngine::Basic>& theExpr, float theRMS): expr{theExpr}, RMS{theRMS}{}

SymEngine::LambdaRealDoubleVisitor eqnEvalHelpers::initLambdaVisitor(const std::vector<symbolAndDat> &symbolsAndDat, const SymEngine::RCP<const SymEngine::Basic>& exprToEval){
    vec_basic symbols;
    for(const auto& symNdat :symbolsAndDat){
        symbols.push_back(symNdat.theSymbol);
    }
    LambdaRealDoubleVisitor evaluator; evaluator.init(symbols, *exprToEval);
    return evaluator;
}

std::pair<std::vector<exprAndRMS>, float> eqnEvalHelpers::returnPerTermAndTotalRMS(const SymEngine::RCP<const SymEngine::Basic>& exprToEval, std::vector<symbolAndDat>& symbolsAndData, std::vector<RCP<const Basic>> argsVec){ if(symbolsAndData.empty()){return {};}
    std::vector<exprAndRMS> returnVec;
    const int numPts = (int)symbolsAndData[0].spanOfDat.size();//shoudl be same all across
    float totalRMS = 0.0f;
    for(const auto& term : argsVec){
        auto evaluator = eqnEvalHelpers::initLambdaVisitor(symbolsAndData, term);
        float RMS = 0.0f;
        std::vector<double> infoPointVec(symbolsAndData.size());
        for(int i = 0; i < numPts; i++){
            for(int q = 0; q < symbolsAndData.size(); q++){
                infoPointVec[q] = symbolsAndData[q].spanOfDat[i];
            }
            RMS += std::powf((float)evaluator.call(infoPointVec), 2.0f);
        }
        RMS = std::sqrt(RMS/numPts);
        returnVec.push_back(exprAndRMS(term, RMS));
        totalRMS += RMS;
    }
    return std::make_pair(returnVec, totalRMS);
}

void Relation_Equation_Constructor::addTestDatasetAndModifyExprVec(std::vector<Dataset> OG_datasets, Dataset testDataset, std::vector<SymEngine::RCP<const SymEngine::Basic>>& exprVecToModify, std::vector<symbolAndDat> correspondingDatAndSymbols){
    
    SymEngine::vec_basic testTerms;
    uint32_t testerTag = testDataset.returnXtag();
    RCP<const Basic> exprOfTester = symbol(synthetic_parser::varNameReturn(testerTag));
    symbolAndDat& testerSymAndDat = *std::find_if(correspondingDatAndSymbols.begin(), correspondingDatAndSymbols.end(), [&](auto derSymAndDat){return SymEngine::eq(*derSymAndDat.theSymbol, *exprOfTester);});
    
    auto findDsetDegree = [](const Dataset& dSet) -> uint32_t{
        switch (dSet.returnRelation()) {
            case RelationshipType::linear:
                return 1;
                break;
            case RelationshipType::quadratic:
                return 2;
                break;
            case RelationshipType::cubic:
                return 3;
                break;
                
            default:
                throw std::runtime_error("Asked to calculate equation for Dataset with null relation!");
                break;
        }
    };
    //only add combos of previously existing datasets with tester dataset if previous datasets were ALREADY EXISTING
    if(!checkIf_noRelationsProvided(OG_datasets)){
        for(const auto& OG_dSet : OG_datasets){
            assert(OG_dSet.returnYtag() == testDataset.returnYtag());//should be the same var being solved for.
            uint32_t tagOf_OG = OG_dSet.returnXtag();
            RCP<const Basic> exprOfOG = symbol(synthetic_parser::varNameReturn(tagOf_OG));
            
            symbolAndDat& OGsymAndDat = *std::find_if(correspondingDatAndSymbols.begin(), correspondingDatAndSymbols.end(), [&](auto derSymAndDat){return SymEngine::eq(*derSymAndDat.theSymbol, *exprOfOG);});
            
            auto testTermVec = returnLegendreCombosForVarsAndAddDatToMatrice(tagOf_OG, findDsetDegree(OG_dSet), testerTag, findDsetDegree(testDataset), {OGsymAndDat, testerSymAndDat});
            for(const auto& combo : testTermVec){testTerms.push_back(combo);}
        }
    }
    auto singleTestTermVec = returnSingleTermLegendresAndAddDatToMatrice(testerTag, findDsetDegree(testDataset), testerSymAndDat);
    for(const auto& term : singleTestTermVec){testTerms.push_back(term);}
    
    exprVecToModify.insert(exprVecToModify.end(), testTerms.begin(), testTerms.end());
}

//only adds the single-term legendre for variable_ONE!!! this is to prevent variable duplication down the road.
SymEngine::vec_basic Relation_Equation_Constructor::returnLegendreCombosForVarsAndAddDatToMatrice(uint32_t  tagOfVarOne, uint powOfVarOne, uint32_t tagOfVarTwo, uint powOfVarTwo, std::array<symbolAndDat, 2> correspondingSymsAndDat, uint degreeCap){
    legendreExprs refVec;
    
    const SymEngine::vec_basic vecOfLegendres = {refVec.degreeZero, refVec.degreeOne, refVec.degreeTwo, refVec.degreeThree};
    
    assert((powOfVarOne <= 3)&&(powOfVarTwo <= 3));
    
    symbolAndDat varOneLegendreSymAndData; symbolAndDat varTwoLegendreSymAndData;
    if(SymEngine::eq(*correspondingSymsAndDat[0].theSymbol, *SymEngine::symbol(synthetic_parser::varNameReturn(tagOfVarOne)))){
        varOneLegendreSymAndData = correspondingSymsAndDat[0]; varTwoLegendreSymAndData = correspondingSymsAndDat[1];
    }else{
        varOneLegendreSymAndData = correspondingSymsAndDat[1]; varTwoLegendreSymAndData = correspondingSymsAndDat[0];
    }
    std::span<float> copyOfOriginalVar1Dat = varOneLegendreSymAndData.spanOfDat;
    std::span<float> copyOfOriginalVar2Data = varTwoLegendreSymAndData.spanOfDat;
    
    //set the span of the two legendre-corresponding symbol and data vectors to local vectors.
    std::vector<float> varOneLegendreDat(varOneLegendreSymAndData.spanOfDat.size());

    std::vector<float> varTwoLegendreDat(varTwoLegendreSymAndData.spanOfDat.size());
    
    varOneLegendreSymAndData.spanOfDat = std::span<float>(varOneLegendreDat.begin(), varOneLegendreDat.size());
    varTwoLegendreSymAndData.spanOfDat = std::span<float>(varTwoLegendreDat.begin(), varTwoLegendreDat.size());
    
    map_basic_basic subsMap;
    
    SymEngine::vec_basic result;
    RCP<const Basic> varOne = SymEngine::symbol(synthetic_parser::varNameReturn(tagOfVarOne));
    RCP<const Basic> varTwo = SymEngine::symbol(synthetic_parser::varNameReturn(tagOfVarTwo));
    
    
    //do not run for both i = 0 and q = 0, that should be done only once and done seperately since otherwise creates rank deficiency.
    for(int i = 1; i <= powOfVarOne; i++){
        
        std::transform(copyOfOriginalVar1Dat.begin(), copyOfOriginalVar1Dat.end(), varOneLegendreDat.begin(), [&](const float& dat){
            float var1CalcVal = -69.420f;
            switch (i) {
                case 1:
                    var1CalcVal = dat;
                    break;
                case 2:
                    var1CalcVal = 0.5f * ((3 * (dat * dat)) -1); //0.5*(3u^2 -1)
                    break;
                case 3:
                    var1CalcVal = 0.5f * ((5.0f * (dat * dat * dat)) - (3.0f * dat));//(0.5 * (5u^3 -3u)
                    break;
                default:
                    throw std::runtime_error("Legendre polynomial degree not present!");
                    break;
            }
            return var1CalcVal;
        });
        
        for(int q = 1; q <= powOfVarTwo; q++){
            if(i +q > degreeCap){break;}
            RCP<const Basic> twoTermPair = vecOfLegendres[i];
                subsMap[refVec.placeholder] = varOne; twoTermPair = twoTermPair->subs(subsMap);
            twoTermPair = mul(twoTermPair, vecOfLegendres[q]);
                subsMap[refVec.placeholder] = varTwo; twoTermPair = twoTermPair->subs(subsMap);
            
            result.push_back(twoTermPair);
            
            std::transform(copyOfOriginalVar2Data.begin(), copyOfOriginalVar2Data.end(), varTwoLegendreDat.begin(), [&](const float& dat){
                float var2CalcVal = -69.420f;
                switch (q) {
                    case 1:
                        var2CalcVal = dat;
                        break;
                    case 2:
                        var2CalcVal = 0.5f * ((3.0f * (dat * dat)) -1.0f); //0.5*(3u^2 -1)
                        break;
                    case 3:
                        var2CalcVal = 0.5f * ((5.0f * (dat * dat * dat)) - (3.0f * dat));//(0.5 * (5u^3 -3u)
                        break;
                    default:
                        throw std::runtime_error("Legendre polynomial degree not present!");
                        break;
                }
                return var2CalcVal;
            });
            
            //we are setting both variable degrees to one since we have already calculated the individual legendre polynomial results for each variable and stored them in the vectors. all that is left to do now is multiply them!
            addVariableDataTo_SGELSY_matrice(tagOfVarOne, 1, tagOfVarTwo, 1, {varOneLegendreSymAndData, varTwoLegendreSymAndData});
        }
    }
    
    return result;
}

SymEngine::vec_basic Relation_Equation_Constructor::returnSingleTermLegendresAndAddDatToMatrice(uint32_t tagOfVar, uint32_t maxPowOfVar, symbolAndDat correspondingSymAndDat){
    
    map_basic_basic subsMap;
    legendreExprs refVec;
    SymEngine::vec_basic resultVec;
    const SymEngine::vec_basic vecOfLegendres = {refVec.degreeZero, refVec.degreeOne, refVec.degreeTwo, refVec.degreeThree};
    auto varSymbol = SymEngine::symbol(synthetic_parser::varNameReturn(tagOfVar));
    subsMap[refVec.placeholder] = varSymbol;
    
    symbolAndDat localSymAndDatCopy; localSymAndDatCopy.theSymbol = correspondingSymAndDat.theSymbol;
    std::vector<float> localLegendreDatCopy(correspondingSymAndDat.spanOfDat.size());
    localSymAndDatCopy.spanOfDat = std::span<float>(localLegendreDatCopy.begin(), localLegendreDatCopy.end());
        auto& sourceDatSpan = correspondingSymAndDat.spanOfDat;
    
    for(int i = 1; i <= maxPowOfVar; i++){
        RCP<const Basic> legendreExpr = vecOfLegendres[i];
        legendreExpr = legendreExpr->subs(subsMap);
        resultVec.push_back(legendreExpr);
        
        switch (i) {
            case 1:
                std::transform(sourceDatSpan.begin(), sourceDatSpan.end(), localLegendreDatCopy.begin(), [&](float& dat){
                    return dat;
                });
                break;
            case 2:
                std::transform(sourceDatSpan.begin(), sourceDatSpan.end(), localLegendreDatCopy.begin(), [](float& dat){
                    return 0.5f * ((3.0f * (dat * dat)) -1.0f);
                });
                break;
            case 3:
                std::transform(sourceDatSpan.begin(), sourceDatSpan.end(), localLegendreDatCopy.begin(), [](float& dat){
                    return 0.5f * ((5.0f * (dat * dat * dat)) - (3.0f * dat));
                });
                break;
                
            default:
                throw std::invalid_argument("Illegal legendre expr value not stored");
                break;
        }
        addVariableDataTo_SGELSY_matrice(tagOfVar, 1, 0, 0, {localSymAndDatCopy});
    }
    
    return resultVec;
}

//if no var 2, just have the power be 0 and/or the tag be 0
//called whenever the new terms are created
void Relation_Equation_Constructor::addVariableDataTo_SGELSY_matrice(uint16_t tagOfVar1, uint16_t powerOfVar1, uint16_t tagOfVar2, uint16_t powerOfVar2, const std::vector<symbolAndDat>& correspondingDatAndSymbols){

    std::span<float> var1Span;
    std::span<float> var2Span;
    if(powerOfVar1 != 0){
        
        var1Span = ([&]()->std::span<float>{
            SymEngine::RCP<const SymEngine::Basic> tag1Expr = SymEngine::symbol(synthetic_parser::varNameReturn(tagOfVar1));
            auto tag1SymAndDat_ITER = std::find_if(correspondingDatAndSymbols.begin(), correspondingDatAndSymbols.end(), [&](const symbolAndDat& symAndDat){return SymEngine::eq(*symAndDat.theSymbol, *tag1Expr);});
            
            assert(tag1SymAndDat_ITER != correspondingDatAndSymbols.end());
            return tag1SymAndDat_ITER->spanOfDat;//at this point supposed to hold float span
        }());
    
    }
    
    if(powerOfVar2 != 0){
        
        var2Span = ([&]()->std::span<float>{
            if(tagOfVar2 == 0){return {};}//if var 2 isnt being calculated for return empty span
            const auto tag2Expr = SymEngine::symbol(synthetic_parser::varNameReturn(tagOfVar2));
            auto tag2SymAndDat_ITER = std::find_if(correspondingDatAndSymbols.begin(), correspondingDatAndSymbols.end(), [&](const symbolAndDat& symAndDat){return SymEngine::eq(*symAndDat.theSymbol, *tag2Expr);});
            
            assert(tag2SymAndDat_ITER != correspondingDatAndSymbols.end());
            return tag2SymAndDat_ITER->spanOfDat;
        }());
        
    }
    
    int sizeOfDat = RelationConstructionMetadata::points_per_var_eqn_construct_calculation_SGELSY;
            functionWork.clear();
            functionWork.reserve(sizeOfDat);
    //if matrix does not have enough capacity to hold new data, reserve enough
    if((matriceData.capacity()-matriceData.size()) <= sizeOfDat){matriceData.reserve(matriceData.capacity()+sizeOfDat+1);}
        int oldDataEndIndex = (int)matriceData.size();
    if(powerOfVar1 != 0){
        //data is already normalized by calculateCoefficients.
        int strideSize = int(var1Span.size()/sizeOfDat); assert(var1Span.size() % sizeOfDat == 0);
        
        for(int k = 0; k < var1Span.size(); k+=strideSize){
            float averageVal = var1Span[k];
            for(int f = 1; f < strideSize; f++){
                averageVal += var1Span[k+f];
            }
            averageVal /= strideSize;
            matriceData.push_back(averageVal);
        }
    }
        if(powerOfVar2 != 0){
            
            int strideSize = int(var2Span.size()/sizeOfDat); assert(var2Span.size() % sizeOfDat == 0);
            
            
            for(int k = 0; k < var2Span.size(); k+=strideSize){
                float averageVal = var2Span[k];
                for(int f = 1; f < strideSize; f++){
                    averageVal += var2Span[k+f];
                }
                averageVal /= strideSize;
                functionWork.push_back(averageVal);
            }
        }
    
    //if both powers are 0 then this is leftas it is with just a bunch of 1's. this happens when its fileld with the constant term of the polynomial.
    if(powerOfVar1 == 0){
        matriceData.resize(matriceData.size()+sizeOfDat,1.0f);//if exponent is 0 then fill with 1 starting from the new data slots.
    }
    std::vector<float> varPow(sizeOfDat, (float)powerOfVar1);//stupid bug cuz these two accidentally got switched aorund leading to vvpowsf reading uninitialized memory
    //now raise that array to the required power
    switch (powerOfVar1) {
        case 2:
            vDSP_vsq(&matriceData[oldDataEndIndex], 1, &matriceData[oldDataEndIndex], 1, sizeOfDat);//squares existing data
            break;
        case 3:
            vvpowsf(&matriceData[oldDataEndIndex], varPow.data(), &matriceData[oldDataEndIndex], &sizeOfDat);//cubes existing data
            break;
        default://dont do anything with a power of 1
            break;
    }
    
    std::fill(varPow.begin(), varPow.end(), (float)powerOfVar2);
    if(powerOfVar2 != 0){//no need to fill with 1's since if exponent was 0 for both this and var1 it was already filled
        for(int e = 0; e < powerOfVar2; e++){
            vDSP_vmul(functionWork.data(), 1, &matriceData[oldDataEndIndex], 1, &matriceData[oldDataEndIndex], 1, sizeOfDat);
        }
    }
    auto isThereIllegalValuesInMatrice = std::find_if(matriceData.begin(), matriceData.end(), [](float& val){
        return std::isnan(val)||std::isinf(val);
    });
    assert(isThereIllegalValuesInMatrice == matriceData.end());
}

















//void VariableData::setData(std::vector<float>& varData){(*data) = varData;}

//inserts the variables listed and resorts the array of variables in coldStorage
/* void RelationDetector::storeVariables(std::vector<VariableData>& variablesToAdd){
    auto& storageVec = coldStorage.variables;
    storageVec.insert(storageVec.end(), variablesToAdd.begin(),variablesToAdd.end());
    std::sort(storageVec.begin(),storageVec.end(),[](const VariableData& var1, const VariableData& var2){
        return var1.tag < var2.tag;
    });
}*/

/*//both variables logged in relation to time
RelationshipType RelationDetector::relationReturn(VariableData var1, VariableData var2){
    auto& vec1 = *var1.returnData();
    auto& vec2 = *var2.returnData();
    if(vec1.size() != vec2.size()){
        throw std::invalid_argument("Variable data sizes do not match for relation-checking!");
    } else if (vec1.size() < 4){
        throw std::invalid_argument("Not enough elements to calculate upto third diff!");
    }
    std::vector<Coordinate> Coordinates = std::vector<Coordinate>(vec1.size());//intiializes an array of coordinate points corresponding to the number of coordinates there are
    for (int u = 0; u < vec1.size(); u++) {
        //sorts the two variable points into coordinates
        Coordinates[u].x = vec1[u];
        Coordinates[u].y = vec2[u];
    }
    //sorts the coordinates in ascending order of x
    std::sort(Coordinates.begin(), Coordinates.end(), [](const Coordinate& coord1, const Coordinate& coord2){
        return coord1.x < coord2.x;
    });
    std::vector<float> DiffsVec1; DiffsVec1.resize(vec1.size());
    std::vector<float> DiffsVec2; DiffsVec2.resize(vec2.size());
    std::vector<float> yOverX; yOverX.resize(vec1.size());
    for (int g = 0; g < DiffsVec1.size(); g++) {
        DiffsVec1[g] = Coordinates[g].x;
        DiffsVec2[g] = Coordinates[g].y;
    }
    for (int n = 0; n < 3; n++) {
            //if first differences are constant, then return a linear relationship
            std::adjacent_difference(DiffsVec1.begin(),DiffsVec1.end(), DiffsVec1.begin());
                DiffsVec1.erase(DiffsVec1.begin());
            std::adjacent_difference(DiffsVec2.begin(), DiffsVec2.end(), DiffsVec2.begin());
                DiffsVec2.erase(DiffsVec2.begin());
        
        yOverX.resize(DiffsVec2.size());
        std::transform(DiffsVec1.begin(), DiffsVec1.end(), DiffsVec2.begin(), yOverX.begin(), std::divides<>());
        
        float meanOfSet = 0.0f;
        float stdDev = 0.0f;
        for (int p = 0; p < yOverX.size(); p++) {
            if(!std::isnan(yOverX[p])){
                meanOfSet += yOverX[p];
            }
        }
        meanOfSet /= yOverX.size();
        
        for (int j = 0; j < yOverX.size(); j++) {
            float addThis = std::pow(yOverX[j]-meanOfSet,2.0f);
            if(!std::isnan(addThis)){stdDev += addThis;}
        }
        stdDev /= DiffsVec1.size();
        stdDev = std::sqrt(stdDev);
            //replace using range as a metric. its a TERRIBLE metric. replace w/mean!!!
            //float maxRange = *(std::max_element(yOverX.begin(),yOverX.end()));
            //float minRange = *(std::min_element(yOverX.begin(), yOverX.end()));
        //float range = maxRange-minRange;
        //if(range < RelationsMetadata::epsilon){range = RelationsMetadata::epsilon;}
        if(std::abs(meanOfSet) < std::abs(RelationsMetadata::epsilon)){meanOfSet = RelationsMetadata::epsilon;}
        float ratio = stdDev/meanOfSet;//range;
        if (std::abs(ratio) < RelationsMetadata::cutoffThresholdForVariableRelation) {
            switch (n) {
                case 0:
                    return RelationshipType::linear;
                    break;
                case 1:
                    return RelationshipType::quadratic;
                    break;
                case 2:
                    return RelationshipType::cubic;
                    break;
            }
        }
    }
    return RelationshipType::null;
}
*/
