//
//  Heirarchial_Storage.cpp
//  Amethyne
//
//  Created by AnshuDiya on 11/7/26.
//


#include "Heirarchial_Storage.hpp"
#include "Var_Storage.hpp"
#include "Nucleus.hpp"
#include "Initialization_Data_header.hpp"
#include "Relations_Header.hpp"

symbolicVariable::symbolicVariable(std::string program_name, SymEngine::RCP<const SymEngine::Basic> assigned_expression): programName{program_name}, expression{assigned_expression}{}

void symbolicVariable::modifyExpression(SymEngine::RCP<const SymEngine::Basic> theExpression, expressionUpdatePasskey passkey){expression = theExpression;}

SymEngine::RCP<const SymEngine::Basic> symbolicVariable::returnExpression() const {return expression;}

std::string symbolicVariable::returnProgramName() const{return programName;}

MomentumStorage::MomentumStorage(){assignedMomentum = 0;}//default constructor

MomentumStorage::MomentumStorage(uint16_t momentum){expressions.reserve(50); assignedMomentum = momentum;}

void MomentumStorage::appendSymbolicVariable(symbolicVariable varToAppend){expressions.push_back(varToAppend);}

const symbolicVariable* MomentumStorage::returnExpressionOfRequestedVariable(std::string variableName) const{//returns nullptr if it doesnt exist
    auto doesVariableExist = std::find_if(expressions.begin(), expressions.end(), [&](const symbolicVariable& theVariable){
        return theVariable.returnProgramName() == variableName;
    });
    if(doesVariableExist != expressions.end()){return &(*doesVariableExist);}else{return nullptr;}
}

void MomentumStorage::updateSymbolicVar(std::string symVarName, SymEngine::RCP<const SymEngine::Basic> newExpr, symbolicVariable::expressionUpdatePasskey passkey){
    auto doesVariableExist = std::find_if(expressions.begin(), expressions.end(), [&](const symbolicVariable& theVariable){
        return theVariable.returnProgramName() == symVarName;
    });
    if(doesVariableExist != expressions.end()){doesVariableExist->modifyExpression(newExpr, passkey);}else{throw std::runtime_error("Momentum asked to update expr of non-existent var!");}
}

std::span<const symbolicVariable> MomentumStorage::returnSpanOfExpressions() const {
    std::span<const symbolicVariable> spanOfExpressions(expressions.begin(), expressions.end());
    return spanOfExpressions;
}

uint16_t MomentumStorage::returnMomentum() const {return assignedMomentum;}

using namespace SymEngine;

Expression_Storage::Expression_Storage(){
    momenti.reserve(20);
}

//assumes that DATASET HAS BEEN CONSTRUCTED WITH ITS TAGS APPROPRIATELY CONVERTED FROM SYNTH_VAR TAGS TO REGULAR VAR TAGS!
//how this is supposed to work is for example when synths have been constructed and test synthetics have passed the first screening, they go through this funcion. the test synth datasets are provided and the variables that are actually related to the test synthetics are called through this function oen by one. if a certain test synth does not pass for ALL the higher-momentum variables it gets called for, nothing proceeds with it.
//returns a vector of pairs of which symbols are good and not
//only supposed to be called when an equation for a certain variable is found. except for goal varibale but thats done through a seperate function
using retType = std::vector<std::pair<uint, bool>>;//supposed to store the variable's tag along with wehter the variable is valid int eh expr or not

//************************************************************************************************************************************
//************************************************************************************************************************************
//***************************this function most probably has issues with duplicate dsets, please take care of that LATER*************
//************************************************************************************************************************************
//************************************************************************************************************************************
retType Expression_Storage::evalTestDsetsAndAppendSymbolicVars(uint16_t tagOfVar, std::span<Dataset> dSetsRelatedToVar, std::optional<std::vector<std::pair<std::vector<synthVarAddon>, uint>>> addonsAndCorrespondingSynthTags, std::optional<std::vector<std::pair<std::span<float>, uint>>> correspondingSynthDat){
    
    retType resultVec;
    std::span<Dataset> existingDsets = Nucleus.coldStorage.returnDatasets_relatedTo_tag(tagOfVar); std::vector<Dataset> dflt = {Dataset(tagOfVar, tagOfVar, RelationshipType::linear)};
    auto makeSymFromDset = [](auto dset)->RCP<const Symbol>{return symbol(synthetic_parser::varNameReturn(dset.returnXtag()));};
    auto makeSymFromTag = [](uint tag)->RCP<const Symbol>{return symbol(synthetic_parser::varNameReturn(tag));};
    
    auto momentumZeroIterator = std::find_if(momenti.begin(), momenti.end(), [&](MomentumStorage& momentum){ //must exist, is defualt initialized
        return momentum.returnMomentum() == 0;
    });
    if(momentumZeroIterator == momenti.end()){MomentumStorage zeroMomentum(0); momenti.push_back(zeroMomentum); momentumZeroIterator = momenti.begin();}
    
    std::optional<RCP<const Basic>> expressionForSymbolicVar;
    std::string program_name_of_new_var = synthetic_parser::varNameReturn(tagOfVar);
    
    auto valididtyCheckIterator = std::find_if_not(dSetsRelatedToVar.begin(), dSetsRelatedToVar.end(), [&](Dataset& dSet){
        return dSet.returnXtag() == tagOfVar;
    });
    if(valididtyCheckIterator == dSetsRelatedToVar.end()){throw std::runtime_error("Variable requested to be appended has relationships provided where its not part of the dependent/y-tag variable!");}
    
    //only non-action variables can have relationshps to something else.
    if(Nucleus.coldStorage.returnVarType_givenTag(tagOfVar) != variableCategory::action){ //also need to implement this along with sgels!
        std::vector<tagAndDat> varTagsAndDat(existingDsets.size()+dSetsRelatedToVar.size());
        for(int counter = 0; auto& tAndD : varTagsAndDat){
                        auto getExistingDsetDat = [&](Dataset& dSet)->decltype(tagAndDat::theDat){return Nucleus.logsManager.returnDataOfRequestedTracker(synthetic_parser::varNameReturn(dSet.returnXtag()));};
                        auto getNewSynthDat = [&](Dataset& dSet)->decltype(tagAndDat::theDat){
                            auto& dat = correspondingSynthDat.value();
                            return (std::find_if(dat.begin(), dat.end(), [&](auto& datVecTagPair){return datVecTagPair.second == dSet.returnXtag();}))->first;};
            tAndD.tag = counter < existingDsets.size() ? existingDsets[counter].returnXtag() : dSetsRelatedToVar[counter-existingDsets.size()].returnXtag();
            tAndD.theDat = counter < existingDsets.size() ? getExistingDsetDat(existingDsets[counter]) : getNewSynthDat(dSetsRelatedToVar[counter]);
            counter++;
        }                                           tagAndDat yTagAndDat; yTagAndDat.tag = tagOfVar; yTagAndDat.theDat =                                        Nucleus.logsManager.returnDataOfRequestedTracker(synthetic_parser::varNameReturn(tagOfVar));
        varTagsAndDat.push_back(yTagAndDat);
        auto testResults = Relation_Equation_Constructor::calculateCoefficients(existingDsets.empty() ? dflt : spanToVec(existingDsets), varTagsAndDat, spanToVec(dSetsRelatedToVar));
        auto dSetsThatPassTesting = testResults.second;
        expressionForSymbolicVar = testResults.first;
        
        //sort the datasets so they can be easily deduplicated.
        std::sort(dSetsThatPassTesting.begin(), dSetsThatPassTesting.end(), [&](Dataset& dSet1, Dataset& dSet2){return dSet1.returnXtag() > dSet2.returnXtag();});
        dSetsThatPassTesting.erase(std::unique(dSetsThatPassTesting.begin(), dSetsThatPassTesting.end(), [&](Dataset& dSet1, Dataset& dSet2){
            return dSet1.returnXtag() == dSet2.returnXtag() && dSet1.returnYtag() == dSet2.returnYtag() && dSet1.returnRelation() == dSet2.returnRelation();
        }), dSetsThatPassTesting.end());
        //resort after std::unique erased duplicate datasets as well as potentially reordering shit
        std::sort(dSetsThatPassTesting.begin(), dSetsThatPassTesting.end(), [&](Dataset& dSet1, Dataset& dSet2){return dSet1.returnXtag() > dSet2.returnXtag();});
        
        //unordered map corresponding to the base tag of a dataset as well as all its corresponding datasets!
        std::unordered_map<uint, std::vector<Dataset>> varsAndCorrespondingDsets;
        for(const auto& dSet : dSetsThatPassTesting){
            varsAndCorrespondingDsets[dSet.returnXtag()].push_back(dSet);
        }
        
        //if an expression wasnt generated cuz it wasnt good enough, return a vector of all false values.
        if(!expressionForSymbolicVar.has_value()){
            retType returnVec; returnVec.reserve(existingDsets.size() + varsAndCorrespondingDsets.size());
            for(const auto& dset : existingDsets){
                returnVec.push_back(std::make_pair(dset.returnXtag(), false));
            }
            for(const auto& baseVarAndTestDset : dSetsThatPassTesting){
                returnVec.push_back(std::make_pair(baseVarAndTestDset.returnXtag(), false));
            }
            return returnVec;
        }
        
        for(const auto& dset : existingDsets){ //existing dsets shouldnt have any dupes?
            resultVec.push_back(std::make_pair(dset.returnXtag(), true)); //push back already existing datasets as true
        }
        auto findTestDset = [&](auto testDset){
            return std::find_if(dSetsThatPassTesting.begin(), dSetsThatPassTesting.end(), [&](auto candidate){return candidate == testDset;});
        };
        for(const auto& testDset : dSetsRelatedToVar){ bool isTestSetUseful = false;
            if(findTestDset(testDset) != dSetsThatPassTesting.end()){isTestSetUseful = true;}
            resultVec.push_back(std::make_pair(testDset.returnXtag(), isTestSetUseful));
        }
        
        
        
        for(auto& [dSetBaseVar, relatedDsets] : varsAndCorrespondingDsets){
            //only append test dataset if it does NOT already exist
            auto& dSetBaseTag = dSetBaseVar;
            if(std::find_if(momenti.begin(), momenti.end(), [&](MomentumStorage& momentum){
                return momentum.returnExpressionOfRequestedVariable(synthetic_parser::varNameReturn(dSetBaseTag)) != nullptr;
            }) == momenti.end()){
                auto varType = Nucleus.coldStorage.returnVarType_givenTag(dSetBaseTag); assert(varType != variableCategory::goal);
                if(varType == variableCategory::metric || varType == variableCategory::action){
                    momentumZeroIterator->appendSymbolicVariable(symbolicVariable(synthetic_parser::varNameReturn(dSetBaseTag), makeSymFromTag(dSetBaseTag)));
                }else if(varType == variableCategory::synthetic){
                    momentumZeroIterator->appendSymbolicVariable(symbolicVariable(synthetic_parser::varNameReturn(dSetBaseTag), synthetic_parser::synthParser([&]()->std::vector<synthVarAddon>{
                        assert(addonsAndCorrespondingSynthTags.has_value()); auto& tagsAndAddons = *addonsAndCorrespondingSynthTags;
                        using insideType = std::pair<std::vector<synthVarAddon>, uint>;
                        auto correspondingAddons = std::find_if(tagsAndAddons.begin(), tagsAndAddons.end(), [&](insideType& addonTagPair){
                            return addonTagPair.second == dSetBaseTag;
                        }); assert(correspondingAddons != tagsAndAddons.end());
                        return correspondingAddons->first;//construct expressions with synth var addons. this returns the vector of corresponding synth var addons
                    }())));
                }else{throw std::invalid_argument("Unkown variable type");}
            }
        }
        
        //if the expression didnt quite get through cuz it wasnt good enoguh it shouldve returned before
        //now need to update expression of the variable all theese datasets are actually relaed to
        auto symbolicVariableBeingSolvedFor = returnSymbolicVariable(synthetic_parser::varNameReturn(tagOfVar));
        auto symsOfExpr = free_symbols(**expressionForSymbolicVar); //need to double dereference since expression for symbolic var is an optional
        map_basic_basic subsMap;
        for(const auto& sym : symsOfExpr){
            subsMap[sym] = returnExprForVar(sym->__str__()); //returns expression in terms of the variables the synthetic itself was constructed hrough
        }
        RCP<const Basic> localCopyOfResultExpr = *expressionForSymbolicVar;
        localCopyOfResultExpr = localCopyOfResultExpr->subs(subsMap);
        localCopyOfResultExpr = expand(localCopyOfResultExpr);
        
        MomentumStorage* momentumOfVarToUpdate = nullptr;
        std::string progNameOfVar = synthetic_parser::varNameReturn(tagOfVar);
        for(int l = 0; l < momenti.size(); l++){if(momenti[l].returnExpressionOfRequestedVariable(progNameOfVar) != nullptr){momentumOfVarToUpdate = &momenti[l];}}
        if(goals[0].returnExpressionOfRequestedVariable(progNameOfVar) != nullptr){momentumOfVarToUpdate = &goals[0];}
        if(momentumOfVarToUpdate != nullptr){
            momentumOfVarToUpdate->updateSymbolicVar(progNameOfVar, *expressionForSymbolicVar, symbolicVariable::expressionUpdatePasskey());
        }else{
            throw std::runtime_error("Requesting to update variable of non-existent momentum!");
        }
        
        
        std::cout << "originalEqn: " << (*expressionForSymbolicVar)->__str__();
        std::cout << "\n\nsubstituedEqn: " << localCopyOfResultExpr->__str__();
        
        
        return resultVec;
    }else{
        throw std::invalid_argument("Action variable cannot be related to anything else!");
    }
}

//goals unlike toehr stuff are default initialized with their own expression and then it is updated as time goes on.
void Expression_Storage::appendGoal(uint16_t tagOfGoal){
    std::string progNameOfGoal = synthetic_parser::varNameReturn(tagOfGoal);
    RCP<const Basic> exprOfGoal = symbol(progNameOfGoal);
    symbolicVariable symVar(progNameOfGoal, exprOfGoal);
    
    goals[0].appendSymbolicVariable(symVar);
}

uint16_t Expression_Storage::returnMomentumOfRequestedVariable(std::string variableName){
    for(int p = 0; p < momenti.size(); p++){
        auto symbolicVarPtr = momenti[p].returnExpressionOfRequestedVariable(variableName);//returns nullptr if it doesnt exist
        if(symbolicVarPtr != nullptr){return momenti[p].returnMomentum();}//if variable exists in this momentum find and return its momentum
    }
    auto symVarPtr = goals[0].returnExpressionOfRequestedVariable(variableName);
    if(symVarPtr != nullptr){return 65336;}//return INFINITY if goal var.
    return 65336;//if variable doesnt exist return momentum of INFINITY
    //throw std::runtime_error("Variable does not exist in heirarchy!");
}

std::string Expression_Storage::returnProgNameOfSymbolicVarOneAboveRequestedMomentum(uint16_t requested_momentum){
    MomentumStorage* targetMomentumPtr = nullptr;
    
    assert(goals.size() > 0);
    
    for(int p = 0; p < momenti.size(); p++){
        if(momenti[p].returnMomentum() == requested_momentum+1){targetMomentumPtr = &momenti[p];}
    }
    //if momentum provided wasnt an existing momentum then pick from the goal momentum a variable one var above
    if(targetMomentumPtr == nullptr){targetMomentumPtr = &goals[0];}
    
    auto spanOfExpr = targetMomentumPtr->returnSpanOfExpressions();
    std::uniform_int_distribution<int> exprDistr(0, (int)spanOfExpr.size()-1);
    auto selectedExprString = (spanOfExpr[exprDistr(Amethyne_rand)]).returnProgramName();
    return selectedExprString;
}

std::span<const MomentumStorage> Expression_Storage::returnStoredMomenti() const {
    std::span<const MomentumStorage> constReturnSpan(momenti.begin(), momenti.end());
    return constReturnSpan;
}

const SymEngine::RCP<const SymEngine::Basic> Expression_Storage::returnExprForVar(std::string progNameOfVar) const{
    assert((momenti.size() > 0)&&(goals.size() > 0));
    
    for(const auto& derMomentum : momenti){
        auto symbolicVarPtr = derMomentum.returnExpressionOfRequestedVariable(progNameOfVar);
        if(symbolicVarPtr != nullptr){return symbolicVarPtr->returnExpression();}
    }
    auto goalPtr = goals[0].returnExpressionOfRequestedVariable(progNameOfVar);
    if(goalPtr != nullptr){return goalPtr->returnExpression();}
    
    throw std::invalid_argument("No such variable!");
}

const symbolicVariable* Expression_Storage::returnSymbolicVariable(std::string progNameOfVar) const{
    assert((momenti.size() > 0)&&(goals.size() > 0));
    for(const auto& derMomentum : momenti){
        auto symbolicVarPtr = derMomentum.returnExpressionOfRequestedVariable(progNameOfVar);
        if(symbolicVarPtr != nullptr){return symbolicVarPtr;}
    }
    auto goalPtr = goals[0].returnExpressionOfRequestedVariable(progNameOfVar);
    if(goalPtr != nullptr){return goalPtr;}
    
    throw std::invalid_argument("No such variable!");
}
