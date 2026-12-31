//
//  Var_Storage.cpp
//  Amethyne
//
//  Created by AnshuDiya on 11/3/26.
//


//#include "Var_Storage.hpp"
#include <numeric>
#include <algorithm>
//#include "Symbolic_representation_logic.hpp"
#include "Data_logs.hpp"
#include "SynthAddon_gen.hpp"
#include "Transfer_Manager.hpp"
#include <random>
#include "TestStorage_Status_logic.hpp"
#include "Initialization_Data_header.hpp"
#include "Nucleus.hpp"
#include "Equation_Form_Converter.hpp"
#include "Goal_solver_Header.h"

using namespace std;


testingGroundMode TESTING_GROUND::queryMode(){return modeOfTestingGround;}

std::span<const Dataset> TESTING_GROUND::returnSpanOfDatasets(passkeyForDatasetTransfer transferPasskey){
    assert(Nucleus.testingGround.Data.results.size() > 0);
    std::span<const Dataset> resultSpan(Nucleus.testingGround.Data.results.begin(), Nucleus.testingGround.Data.results.end());
    return resultSpan;
}

//testing results with eachs truct containign the datasets related to a single variable thats the x-tag
std::vector<testGroundResultReturn> TESTING_GROUND::returnTestingResults(passkeyForDatasetTransfer transferPasskey){
    
    auto& resultsvec = Nucleus.testingGround.Data.results;
    std::unordered_map<uint16_t, uint16_t> unique_xTags;//records all the unique x-tags in the results vec
    for(int j = 0; j < resultsvec.size(); j++){
        assert(static_cast<uint16_t>(resultsvec[j].returnRelation()) < static_cast<uint16_t>(RelationshipType::sentinel));//no illegal vals
        if(resultsvec[j].returnRelation() != RelationshipType::null){
            //if the x-tag was a synth then the x-tag is the tag that relates hte synth's position in the batch it was created.
            unique_xTags.try_emplace(resultsvec[j].returnXtag(), resultsvec[j].returnYtag());//stores x-tag, y-tag.
        }
    }
    std::vector<testGroundResultReturn> returnVec; returnVec.reserve(resultsvec.size());
    for(const auto& [key, value]: unique_xTags){
        testGroundResultReturn resultStruct;
        auto spanOfCorrespondingDatasets = return_req_relationTag_related_datasets(key, false);//dSets related to x-tag
        resultStruct.datasetsCorrespondingToVar = spanOfCorrespondingDatasets;
        resultStruct.tagOfVar = key;//if the testing ground was in exploring mode the tag is the synth's position n the batch it was amde i believe else it is the real tag of the authentic used for the relationships.
        
        auto addonsPasskey = statusUpdaters::ExplorationUpdaters::testingGroundPasskey();
        auto potentialSynthAddons = statusUpdaters::ExplorationUpdaters::returnAddonsCorrespondingToTag(key, addonsPasskey);
        if(!potentialSynthAddons.empty()){//if not empty then the x-tag is a test synthetic!
            std::span<const synthVarAddon> correspondingAddons = potentialSynthAddons;
            resultStruct.correspondingAddons = correspondingAddons;
            
            auto spanOfCalculatedDat = statusUpdaters::ExplorationUpdaters::returnPointsCorrespondingToTag(key, addonsPasskey);
            resultStruct.spanOfCorrespondingSynthData = spanOfCalculatedDat;
        }
        
        returnVec.push_back(resultStruct);
    }
    
    return returnVec;
}


//returns a span of all the datasets related to the requested tag. for example if y tag requested then span of all dataset with that tag as the y_tag
std::span<Dataset> TESTING_GROUND::return_req_relationTag_related_datasets(uint16_t tag, bool sort_by_y_tag){
    if(testSynthTagSTATUS != datasetSynthTagConvertStatus::testSynthsTagsConverted){
        throw std::runtime_error("Datasets accessed before thier temporary synthetic tags have been converted!!!");
    }
    auto& dSetVec = Nucleus.testingGround.Data.results;
    std::sort(dSetVec.begin(), dSetVec.end(), [sort_by_y_tag](Dataset& dSet1, Dataset& dSet2){
        if(sort_by_y_tag){
            return dSet1.returnYtag() < dSet2.returnYtag();
        }else{
            return dSet1.returnXtag() < dSet2.returnXtag();
        }
    });
    auto startDSetIterator = (lower_bound(dSetVec.begin(), dSetVec.end(), tag, [&](Dataset& dSet, uint16_t tag){
        return (sort_by_y_tag) ? dSet.returnYtag() < tag : dSet.returnXtag() < tag;
    }));
    auto endDSetIterator = (upper_bound(dSetVec.begin(), dSetVec.end(), tag, [&](uint16_t tag, Dataset& dSet){
        return (sort_by_y_tag) ? tag < dSet.returnYtag() : tag < dSet.returnXtag();
    }));
    std::span<Dataset> dSetSpanReturn(startDSetIterator, endDSetIterator-startDSetIterator);
    
    if(!sort_by_y_tag){
        //resort back to y-tag sorting
        std::sort(dSetVec.begin(), dSetVec.end(), [](Dataset& dSet1, Dataset& dSet2){
            return dSet1.returnYtag() < dSet2.returnYtag();
        });
    }
    return dSetSpanReturn;
}

int TESTING_GROUND::return_yTag_of_dSet(uint16_t indexOfDset){
    auto& results = Nucleus.testingGround.Data.results;
    if(indexOfDset >= results.size()){throw std::runtime_error("Requested dataset indice exceeds results array size!");}
    return results[indexOfDset].returnYtag();
}

int TESTING_GROUND::return_xTag_of_dSet(uint16_t indexOfDset){
    auto& results = Nucleus.testingGround.Data.results;
    if(indexOfDset >= results.size()){throw std::runtime_error("Requested dataset indice exceeds results array size!");}
    return results[indexOfDset].returnXtag();
}

RelationshipType TESTING_GROUND::return_relation_of_dSet(uint16_t indexOfDset){
    auto& results = Nucleus.testingGround.Data.results;
    if(indexOfDset >= results.size()){throw std::runtime_error("Requested dataset indice exceeds results array size!");}
    return results[indexOfDset].returnRelation();
}




variableCategory cold_Storage::returnVarType_givenTag(uint16_t tag){
    int tagMod4 = tag%4;
    switch (tagMod4) {
        case 0:
            return variableCategory::action;
            break;
        case 1:
            return variableCategory::metric;
            break;
        case 2:
            return variableCategory::synthetic;
            break;
        case 3:
            return variableCategory::goal;
            break;
        default:
            throw std::invalid_argument("Tag type not found!!!");
    }
}

const actionVar& cold_Storage::returnConstReferenceToActionVar(uint16_t tag){
    auto& actionVarsVec = Nucleus.coldStorage.Data.actionVariables;
    auto indexOfActionVar_ITER = std::find_if(actionVarsVec.begin(), actionVarsVec.end(), [&](actionVar& aVar){
        return aVar.return_tag() == tag;
    });
    assert(indexOfActionVar_ITER != actionVarsVec.end());
    const auto& returnVal =  *indexOfActionVar_ITER;
    return returnVal;
}

const metricVar& cold_Storage::returnConstReferenceToMetricVar(uint16_t tag){
    auto& metricVarsVec = Nucleus.coldStorage.Data.metricVariables;
    auto indexOfmetricVar_ITER = std::find_if(metricVarsVec.begin(), metricVarsVec.end(), [&](metricVar& mVar){
        return mVar.return_tag() == tag;
    });
    assert(indexOfmetricVar_ITER != metricVarsVec.end());
    const auto& returnVal =  *indexOfmetricVar_ITER;
    return returnVal;
}

std::vector<uint16_t> cold_Storage::returnRandTags(int numTags){
    assert(numTags <= (returnALL_TAGS()).size());//numTags to generate must be lesser than or equal to the number of total tags
    
    std::bernoulli_distribution biasedCoinFlip(0.9);
    std::vector<uint16_t> returnVec;
    //90% chance for one of the tags to be in the same momentum as the initial momentum and 10% to not.
    bool useSameMomentumY_Tag = false;//currently set to false for testing with all synthetics being at the same momentum    //biasedCoinFlip(Amethyne_rand);
        auto spanOfMomenti = Nucleus.ExpressionStorage.returnStoredMomenti();//NO goal tags are contained in this stuff.
    
    
    if(spanOfMomenti.size() <= 0){//if no expressions have been appended yet, just return random tags from cold storage regardless of momentum
        std::vector<uint16_t> tagsToPickFrom = returnALL_TAGS();
        assert(tagsToPickFrom.size() > 0);
        std::uniform_int_distribution<uint16_t> randTag(0, tagsToPickFrom.size()-1);
        for(int y = 0; y < numTags; y++){
            uint16_t pickedTag = tagsToPickFrom[randTag(Amethyne_rand)];
            if(returnVarType_givenTag(pickedTag) != variableCategory::goal){
                returnVec.push_back(pickedTag);
            }else{
                y--; continue;//if the tag selected was a goal tag and obviously a syntehtic cant be made up out of the goal itself then rerun the iteration
            }
        }
        
    }else{
        std::uniform_int_distribution<uint16_t> momentumToSelect(0, spanOfMomenti.size()-1);
        auto& selectedMomentum = spanOfMomenti[momentumToSelect(Amethyne_rand)];//returns a momentum to select in the range of momentums
        
        
        auto selectedExpressions = selectedMomentum.returnSpanOfExpressions();
        
        for(int g = 0; g < numTags; g++){
            bool tagIsPresentInResultVec = true;
            SymEngine::RCP<const SymEngine::Basic> selectedTagExpression;
            
            while(tagIsPresentInResultVec){
                
                if((!useSameMomentumY_Tag)&&(spanOfMomenti.size() > 1)){
                    int newMomentum = selectedMomentum.returnMomentum();
                    while (newMomentum == selectedMomentum.returnMomentum()) {
                        const MomentumStorage* candidateMomentum = &spanOfMomenti[momentumToSelect(Amethyne_rand)];
                        newMomentum = (*candidateMomentum).returnMomentum();
                        if(newMomentum != selectedMomentum.returnMomentum()){selectedExpressions = (*candidateMomentum).returnSpanOfExpressions();}
                    }
                }
                //no goal tags will be selected
                int candidateTag;
                std::uniform_int_distribution<uint16_t> randExprGen(0, selectedExpressions.size()-1);
                std::string progNameofSelectedExpr = selectedExpressions[randExprGen(Amethyne_rand)].returnProgramName();
                selectedTagExpression = SymEngine::symbol(progNameofSelectedExpr);
                auto selected_TagExpr_Iterator = variableMap.find(selectedTagExpression);
                if(selected_TagExpr_Iterator == variableMap.end()){
                    candidateTag = Nucleus.coldStorage.synthVarManager.returnTagGivenVarSymbol(SymEngine::rcp_static_cast<const SymEngine::Symbol>(selectedTagExpression));
                } else{
                    candidateTag = (selected_TagExpr_Iterator->second).tag;
                }
                auto isCandidateAlreadyPresent = std::find(returnVec.begin(), returnVec.end(), candidateTag);
                
                if(isCandidateAlreadyPresent == returnVec.end()){//if tag isnt already present, exit while loop
                    returnVec.push_back(candidateTag);
                    tagIsPresentInResultVec = false;//couldve also used break; but this is safer
                }
            }
        }
    }
    return returnVec;
}

cold_Storage::SYNTH_VAR_MANAGER::SYNTH_VAR_MANAGER(){
    resultVec.reserve(100);
}

void cold_Storage::SYNTH_VAR_MANAGER::sortSynthsByTag(){
    auto& sVarsVec = Nucleus.coldStorage.synthVarManager.syntheticVariables;
    std::sort(sVarsVec.begin(), sVarsVec.end(), [](synthVar& var1, synthVar& var2){
        return var1.returnTag() < var2.returnTag();
    });
}

std::vector<permanentSynthAddon>* cold_Storage::SYNTH_VAR_MANAGER::returnOpsForRequestedTag(const uint16_t tag){
    resultVec.clear();
    sort(syntheticVariables.begin(), syntheticVariables.begin(), [](synthVar& synth1, synthVar& synth2){
        return synth1.returnTag() < synth2.returnTag();
    });
    auto startIterator = lower_bound(syntheticVariables.begin(), syntheticVariables.end(), tag, [](synthVar& derSynth, uint16_t tag){
        return derSynth.returnTag() < tag;
    });
    int startIndice = int(syntheticVariables.begin()-startIterator);
    auto targetSynth = syntheticVariables[startIndice];
    auto linkedAddons = targetSynth.returnLinkedAddons();
    resultVec.reserve(linkedAddons.size());//resizes to number of synthetic addons chained for this variable
    for(int n = 0; n < linkedAddons.size();n ++){
        //fill the result vector with the synthetic addons
        resultVec.push_back(linkedAddons[n]);
    }
    return &resultVec;
}

std::string cold_Storage::SYNTH_VAR_MANAGER::return_programNameOf_taggedVar(const uint16_t tag){
    if(Nucleus.coldStorage.returnVarType_givenTag(tag) == variableCategory::synthetic){
        auto iteratorOfRequestedVar = std::find_if(syntheticVariables.begin(), syntheticVariables.end(), [&](synthVar& derSynth){
            return derSynth.returnTag() == tag;
        });
        return iteratorOfRequestedVar->returnName();
    }else{
        std::string nullStr = "";
        return nullStr;
    }
}

domain cold_Storage::SYNTH_VAR_MANAGER::returnRangeOfTaggedVar(const uint16_t tag){
    domain emptyDomain(0.0f, 0.0f);
    if(Nucleus.coldStorage.returnVarType_givenTag(tag) == variableCategory::synthetic){
        auto iterator = std::find_if(syntheticVariables.begin(), syntheticVariables.end(), [&](synthVar& derSynth){
            return derSynth.returnTag() == tag;
        });
        return (iterator != syntheticVariables.end()) ? iterator->returnRange() : emptyDomain;
    }else{
        return emptyDomain;
    }
}

uint16_t cold_Storage::SYNTH_VAR_MANAGER::returnTagGivenVarSymbol(const SymEngine::RCP<const SymEngine::Symbol>& symbolToSearchFor){
    
    auto iteratorToSymbol = synthVarMap.find(symbolToSearchFor);
    assert(iteratorToSymbol != synthVarMap.end());
    return iteratorToSymbol->second;
}

//does nothing for now. the goal rn is to just get the symbolic regression function to actually generate an equation
void cold_Storage::SYNTH_VAR_MANAGER::updateRangeOfAllSynthVars(){
    /*SymEngine::vec_basic expressionsOfSynthVars;
    for(const auto& syntheticVar : syntheticVariables){
        SymEngine::RCP<const SymEngine::Basic> ExprOfSynth = Nucleus.ExpressionStorage.returnExprForVar(syntheticVar.returnName());
        expressionsOfSynthVars.push_back(ExprOfSynth);
    }
    calculateBernsteinCoeffs calcTheRange;
    std::vector<domain> rangeOfSynths(expressionsOfSynthVars.size(), domain(-69.420f, 69.420f));
    std::vector<minMaxCoeffsAndGrevillePts> outputVec(rangeOfSynths.size());
    calcTheRange.findMaxAndMinBernsteinCoeffs(expressionsOfSynthVars, &outputVec, nullptr);
    assert(outputVec.size() == rangeOfSynths.size());//the bernstein logic modifies the outputVec to be the required size which should be the # of domains/vars
    for(int u = 0;const auto& synth : syntheticVariables){
        std::vector<synthVarAddon> synthAddons;
        for(const auto& permAddon : synth.returnLinkedAddons()){
            synthAddons.push_back(synthVarAddon(permAddon.returnAddonMorphOp(), permAddon.returnAddonModOp(), permAddon.returnAddonTag()));
        }
        ** ascension to find max **
        auto exprOfSynth = synthetic_parser::synthParser(synthAddons);
        std::vector<gradientAscenderDatInitializer> initializationDat;
        for(const auto& sym : SymEngine::free_symbols(*exprOfSynth)){
            //grad
        }
        **                       **
    }
    
    auto passkeyToUpdateRange = synthVar::RangeUpdatePasskey();
    for(int i = 0; i < syntheticVariables.size(); i++){
        syntheticVariables[i].updateRange(rangeOfSynths[i], passkeyToUpdateRange);
    }*/
}

/*void cold_Storage::SYNTH_VAR_MANAGER::updateNewSynthVarRange(newSynthVarPtr returnValFromAddingSynth, addSyntheticPasskey derPasskey) {
    auto& newSynthVar = *(returnValFromAddingSynth.newSynthPtr);//the refreence to the newly pushed back synthetic variable
    
    SymEngine::RCP<const SymEngine::Basic> exprOfSynth = Relation_Equation_Constructor::calculateCoefficients(newSynthVar.returnTag());
    calculateBernsteinCoeffs calcTheDomain;//bernstein coeffs min/max bound the variable to a specific domain
    domain synthDomain(69.420f, 69.420f);//will be overwritten by the bernstein kernel
    calcTheDomain.findMaxAndMinBernsteinCoeffs(exprOfSynth, &synthDomain, nullptr);
    GPU_lieutenant::FIRE_AWAY();
    assert((synthDomain.min != 69.420f)&&(synthDomain.max != 69.420f));
    
    auto freedSymbols = SymEngine::free_symbols(*exprOfSynth);
    for(const auto& derSymbol: freedSymbols){
        uint16_t tagOfSymbol = Nucleus.coldStorage.returnTag_givenVarSymbol(SymEngine::rcp_static_cast<const SymEngine::Symbol>(derSymbol));
        domain domainOfSymbol = Nucleus.coldStorage.returnDomain(tagOfSymbol);
        
        std::cout << "\nDomain of "; std::cout << derSymbol->__str__(); std::cout << " is "; std::cout << domainOfSymbol.min; std::cout << ", ";
        std::cout << domainOfSymbol.max; std::cout << " Its calculated bernstein min/max coefficients are "; std::cout << synthDomain.min; std::cout << ", "; std::cout << synthDomain.max; std::cout << " The expression is "; std::cout << exprOfSynth->__str__();
    }
    
    auto passkeyToUpdateRange = synthVar::RangeUpdatePasskey();
    newSynthVar.updateRange(synthDomain, passkeyToUpdateRange);
}*/

cold_Storage::SYNTH_VAR_MANAGER::newSynthVarPtr cold_Storage::SYNTH_VAR_MANAGER::addSyntheticVariable(std::vector<synthVarAddon> addonsForSynth, uint tagForSynth, addSyntheticPasskey derPasskey){
    
    std::vector<permanentSynthAddon> addonsConvertedToPermanence;
    auto& cStorage = Nucleus.coldStorage;
    for(const auto& addon : addonsForSynth){
        permanentSynthAddon::linkage linkageOfPermAddon;
        
        if(cStorage.returnVarType_givenTag(addon.returnTag()) == variableCategory::synthetic){
            linkageOfPermAddon = permanentSynthAddon::linkage::linkedToSynthetic;
        }else{
            linkageOfPermAddon = permanentSynthAddon::linkage::linkedToAuthentic;
        }
        
        const permanentSynthAddon addonToAppend = permanentSynthAddon(linkageOfPermAddon, addon);
        addonsConvertedToPermanence.push_back(addonToAppend);
    }
    syntheticAddons.insert(syntheticAddons.end(), addonsConvertedToPermanence.begin(), addonsConvertedToPermanence.end());
    std::span<permanentSynthAddon> newAddonsSpan(syntheticAddons.end() - addonsForSynth.size(), syntheticAddons.end());
    
    std::string progName = synthetic_parser::varNameReturn(tagForSynth);
    
    
    syntheticVariables.push_back(synthVar((uint16_t)tagForSynth, newAddonsSpan, progName));
    synthVar* ptrToNewSynth = &syntheticVariables[syntheticVariables.size()-1];
    
    SymEngine::RCP<const SymEngine::Basic> exprOfVar = SymEngine::symbol(progName);
    synthVarMap.try_emplace(exprOfVar, tagForSynth);
    
    newSynthVarPtr returnStruct; returnStruct.newSynthPtr = ptrToNewSynth; return returnStruct;
}

std::vector<uint16_t> cold_Storage::SYNTH_VAR_MANAGER::returnALL_SYNTH_TAGS(){
    std::vector<uint16_t> returnVec;
    for(int e = 0; e < syntheticVariables.size(); e++){returnVec.push_back(syntheticVariables[e].returnTag());}
    
    return returnVec;
}


void cold_Storage::addDataset(Dataset dataSetToAdd, TransferManagerPasskey thePasskey){
    auto doesDsetExist = std::find_if(Nucleus.coldStorage.Data.datasetLogs.begin(), Nucleus.coldStorage.Data.datasetLogs.end(), [&](Dataset& dSet1){
        return (dataSetToAdd.returnRelation() == dSet1.returnRelation())&&(dataSetToAdd.returnXtag() == dSet1.returnXtag())&&(dataSetToAdd.returnYtag() == dSet1.returnYtag());
    });
    if(doesDsetExist == Nucleus.coldStorage.Data.datasetLogs.end()){
        Nucleus.coldStorage.Data.datasetLogs.push_back(dataSetToAdd);
    }
}

std::span<Dataset> cold_Storage::returnDatasets_relatedTo_tag(uint16_t relatedTag){
    auto& theDsets = Nucleus.coldStorage.Data.datasetLogs;
    //assert(theDsets.size() > 0);
    std::sort(theDsets.begin(), theDsets.end(), [&](Dataset& dSet1, Dataset& dSet2){//sorts dSets to begin with
        return dSet1.returnYtag() < dSet1.returnYtag();
    });
    
    auto startDSetIterator = (lower_bound(theDsets.begin(), theDsets.end(), relatedTag, [&](Dataset& dSet, uint16_t tag){
        return dSet.returnYtag() < tag;
    }));
    auto endDSetIterator = (upper_bound(theDsets.begin(), theDsets.end(), relatedTag, [&](uint16_t tag, Dataset& dSet){
        return tag < dSet.returnYtag();
    }));
    std::span<Dataset> dSetSpanReturn(startDSetIterator, endDSetIterator-startDSetIterator);
    
    return dSetSpanReturn;
}


void cold_Storage::addActionVar(TransferManagerPasskey passkey, actionVar varToAdd){
    std::string userAlottedName = varToAdd.return_name();
    uint16_t tag = varToAdd.return_tag();
    UserAllotedNameAndTag returnStruct; returnStruct.UserAllotedName = userAlottedName; returnStruct.tag = tag;
    SymEngine::RCP<const SymEngine::Basic> symbolOfVar = SymEngine::symbol(varToAdd.return_program_name());
    variableMap.try_emplace(symbolOfVar, returnStruct);
    Nucleus.coldStorage.Data.actionVariables.push_back(varToAdd);
}
void cold_Storage::addMetricVar(TransferManagerPasskey passkey, metricVar varToAdd){
    std::string userAllotedName = varToAdd.return_name();
    uint16_t tag = varToAdd.return_tag();
    UserAllotedNameAndTag returnStruct; returnStruct.UserAllotedName = userAllotedName; returnStruct.tag = tag;
    SymEngine::RCP<const SymEngine::Basic> symbolOfVar = SymEngine::symbol(varToAdd.return_program_name());
    variableMap.try_emplace(symbolOfVar, returnStruct);
    Nucleus.coldStorage.Data.metricVariables.push_back(varToAdd);
}

void cold_Storage::addGoalVar(TransferManagerPasskey passkey, GoalVariable varToAdd){
    std::string userAlottedName = varToAdd.returnUserAlottedName();
    uint16_t tag = varToAdd.returnTag();
    UserAllotedNameAndTag returnStruct; returnStruct.UserAllotedName = userAlottedName; returnStruct.tag = tag;
    SymEngine::RCP<const SymEngine::Basic> symbolOfVar = SymEngine::symbol(varToAdd.returnProgramName());
    variableMap.try_emplace(symbolOfVar, returnStruct);
    Nucleus.coldStorage.Data.goals.push_back(varToAdd);
}

//returns empty str if var does not exist
std::string cold_Storage::return_programNameOf_taggedVar(const uint16_t tag){
    std::string emptyStr = "";
    if(returnVarType_givenTag(tag) == variableCategory::action){ //action variable
        auto iterator = std::find_if(Nucleus.coldStorage.Data.actionVariables.begin(), Nucleus.coldStorage.Data.actionVariables.end(), [&](actionVar& derActionVar){
            return derActionVar.return_tag() == tag;
        });
        if(iterator != Nucleus.coldStorage.Data.actionVariables.end()){
            return iterator->return_program_name();
        }else{
            return emptyStr;
        }
    }else if(returnVarType_givenTag(tag) == variableCategory::metric){
        auto iterator = std::find_if(Nucleus.coldStorage.Data.metricVariables.begin(), Nucleus.coldStorage.Data.metricVariables.end(), [&](metricVar& derMetricVar){
            return derMetricVar.return_tag() == tag;
        });
        return (iterator != Nucleus.coldStorage.Data.metricVariables.end()) ? iterator->return_program_name() : emptyStr;
    }else if(returnVarType_givenTag(tag) == variableCategory::synthetic){
        Nucleus.coldStorage.synthVarManager.return_programNameOf_taggedVar(tag);
    }else if(returnVarType_givenTag(tag) == variableCategory::goal){
        auto iterator = std::find_if(Nucleus.coldStorage.Data.goals.begin(), Nucleus.coldStorage.Data.goals.end(), [&](GoalVariable& theGoalVar){
            return theGoalVar.returnTag() == tag;
        });
        if(iterator != Nucleus.coldStorage.Data.goals.end()){
            return iterator->returnProgramName();
        } else{
            throw std::runtime_error("Unrecognized variable tag!");
        }
    }
        return emptyStr;
}

uint16_t cold_Storage::returnTag_givenVarSymbol(const SymEngine::RCP<const SymEngine::Symbol>& varSymbol){
    auto variableIterator = variableMap.find(varSymbol);
    if(variableIterator != variableMap.end()){
        uint16_t variableTag = (variableIterator->second).tag;
        return variableTag;
    }else{
        return Nucleus.coldStorage.synthVarManager.returnTagGivenVarSymbol(varSymbol);//if not in this map must be in synth var map. if not there too assertion catches it.
        //throw std::invalid_argument("Symbol not stored in unordered map!!!");
    }
}

domain cold_Storage::returnDomain(uint16_t tag){
    domain emptyDomain(0.0f, 0.0f);
    variableCategory varType = returnVarType_givenTag(tag);
    switch (varType) {
        case variableCategory::action:{
            auto& actionVarVec = Nucleus.coldStorage.Data.actionVariables;
            auto iterator = std::find_if(actionVarVec.begin(), actionVarVec.end(), [&](actionVar& derActionVar){
                return derActionVar.return_tag() == tag;
            });
            if(iterator != actionVarVec.end()){
                return iterator->returnDomain();
            }else{
                return emptyDomain;
            }
        }
            break;
        case variableCategory::metric:{
            auto& metricVarVec = Nucleus.coldStorage.Data.metricVariables;
            auto iterator = std::find_if(metricVarVec.begin(), metricVarVec.end(), [&](metricVar& derMetricVar){
                return derMetricVar.return_tag() == tag;
            });
            return (iterator != metricVarVec.end()) ? iterator->returnDomain() : emptyDomain;
        }
            break;
        case variableCategory::synthetic: {
            return Nucleus.coldStorage.synthVarManager.returnRangeOfTaggedVar(tag);
        }
    }
    return emptyDomain;
}

//intended for testing purposes so loop isnt exactly fast
std::string cold_Storage::returnProgName_given_UserAlottedName(std::string UserAlottedName){
    auto& DataStruct = Nucleus.coldStorage.Data;
    for(int e = 0; e < DataStruct.actionVariables.size(); e++){
        if(DataStruct.actionVariables[e].return_name() == UserAlottedName){return DataStruct.actionVariables[e].return_program_name();}
    }
    for(int w = 0; w < DataStruct.metricVariables.size(); w++){
        if(DataStruct.metricVariables[w].return_name() == UserAlottedName){return DataStruct.metricVariables[w].return_program_name();}
    }
    for(int s = 0; s < DataStruct.goals.size(); s++){
        if(DataStruct.goals[s].returnUserAlottedName() == UserAlottedName){return DataStruct.goals[s].returnProgramName();}
    }
    throw std::invalid_argument("No such authentic variable with given user-alotted name exists!");
}

std::string cold_Storage::returnUserAlottedName_givenSymbol(SymEngine::RCP<const SymEngine::Basic> symbol){
    auto userName_andDat = variableMap.find(symbol);
    if(userName_andDat == variableMap.end()){throw std::invalid_argument("Symbol does not exist as an authentic!");}
    std::string userAlottedName = userName_andDat->second.UserAllotedName;
    return userAlottedName;
}


std::vector<uint16_t> cold_Storage::returnALL_TAGS(){
    std::vector<uint16_t> returnVec = Nucleus.coldStorage.synthVarManager.returnALL_SYNTH_TAGS();
    auto& DataStruct = Nucleus.coldStorage.Data;
    for(int q = 0; q < DataStruct.metricVariables.size(); q++){returnVec.push_back(DataStruct.metricVariables[q].return_tag());}
    for(int q = 0; q < DataStruct.actionVariables.size(); q++){returnVec.push_back(DataStruct.actionVariables[q].return_tag());}
    for(int q = 0; q < DataStruct.goals.size(); q++){returnVec.push_back(DataStruct.goals[q].returnTag());}
    
    return returnVec;
}
