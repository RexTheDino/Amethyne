//
//  Transfer_Manager.cpp
//  Amethyne
//
//  Created by AnshuDiya on 11/9/26.
//


#include "Transfer_Manager.hpp"
#include "Var_Storage.hpp"
#include "Initialization_Data_header.hpp"
#include "Metadata.h"
#include "Nucleus.hpp"
#include "TestStorage_Status_logic.hpp"
#include "Equation_Form_Converter.hpp"
#include "Heirarchial_Storage.hpp"

testingTagManager::synthAndRealRelationTestPair::synthAndRealRelationTestPair(uint16_t assignedRealTag, uint16_t assignedSynthTestTag){
    if((assignedRealTag % 2 != 0)||(assignedSynthTestTag % 2 != 1)){
        throw std::invalid_argument("Real-tester-tag is NOT even OR synth tester tag is NOT odd!");
    }
    realTag = assignedRealTag;//x-tag
    testTag = assignedSynthTestTag;//x-tag
}

uint16_t testingTagManager::synthAndRealRelationTestPair::returnX_Tag(){return testTag;}
uint16_t testingTagManager::synthAndRealRelationTestPair::returnY_Tag(){return realTag;}

testingTagManager::authenticTestPair::authenticTestPair(uint16_t assignedX_tag, uint16_t assignedY_tag): tagX{assignedX_tag}, tagY{assignedY_tag}{}
uint16_t testingTagManager::authenticTestPair::returnX_tag(){return tagX;}
uint16_t testingTagManager::authenticTestPair::returnY_tag(){return tagY;}

void testingTagManager::createTestTags(){
    assert(statusOfTestTagManager == managerStatus::cleared);//needs to have returned test pairs before this step is taken
    
    realTagsToTestTags.clear();//clears all previous vals
            statusOfTestTagManager = managerStatus::cleared;//is now freshly reset
    
    std::vector<uint16_t> everyTag = Nucleus.coldStorage.returnALL_TAGS();
    std::sort(everyTag.begin(), everyTag.end(), [](uint16_t& tag1, uint16_t& tag2){//sorts vec of tags in ascending order
        return tag1 < tag2;
    });
    for(int a = 0; a < everyTag.size(); a++){
        int modified_even_only_Tag = (a*2);//only even tags
        realTagsToTestTags[everyTag[a]] = modified_even_only_Tag;
    }
    
    statusOfTestTagManager = managerStatus::createdTestTags;
}

uint16_t testingTagManager::realTagToTestTag(uint16_t realTag){
    auto returnValIterator = realTagsToTestTags.find(realTag);
    return (returnValIterator != realTagsToTestTags.end()) ? returnValIterator->second : throw std::runtime_error("Tag-value pair does not exist!");
}

std::unordered_map<uint16_t, uint16_t> testingTagManager::mapOftestTagsToRealTags(){
    
    assert(realTagsToTestTags.size() > 0);//cant have been cleared when this step is performed
    std::unordered_map<uint16_t, uint16_t> returnMap; returnMap.reserve(realTagsToTestTags.size());
    for(const auto& [key, value]: realTagsToTestTags){
        returnMap[value] = key;
    }
    
    return returnMap;
}

//returns tagy--real var one momentum above, tagX--synth tester
std::vector<testingTagManager::synthAndRealRelationTestPair> testingTagManager::returnRandomSynthTestPairTags(uint16_t momentumSynthTagsWereGeneratedAt){
    assert(statusOfTestTagManager == managerStatus::createdTestTags);
    
    std::vector<testingTagManager::synthAndRealRelationTestPair> resultVec;
    
    int sizeOfMap = (int)realTagsToTestTags.size();
    int totalNumTags = varCreationMetadata::synthVarBatchLimit * sizeOfMap;
                                                                            if((totalNumTags) >= 100000){totalNumTags = 100000;}
        resultVec.reserve(totalNumTags);
    std::uniform_int_distribution<uint16_t> randomRealTestTagGen(0, sizeOfMap-1);
    std::uniform_int_distribution<uint16_t> randomSynthTesterTagGen(0, varCreationMetadata::synthVarBatchLimit-1);//doing -1 since starting count from 0.
    
    //returns only relation pairs with vars a momentum above. if only one momentumt heyre paired with goal variables.
    for(int w = 0; w < totalNumTags; w++){//sizeOfMap*batchLimit <= 10000 number of pairs
        auto randomTagStringInMomentumAbove =  Nucleus.ExpressionStorage.returnProgNameOfSymbolicVarOneAboveRequestedMomentum(momentumSynthTagsWereGeneratedAt);
        SymEngine::RCP<const SymEngine::Basic> exprOfVar = SymEngine::symbol(randomTagStringInMomentumAbove);
        auto tagOfVar = Nucleus.coldStorage.returnTag_givenVarSymbol(rcp_static_cast<const SymEngine::Symbol>(exprOfVar));
        auto testTagOfVarOneMomentumAbove_ITER = realTagsToTestTags.find(tagOfVar); assert(testTagOfVarOneMomentumAbove_ITER != realTagsToTestTags.end());
            int randomTesterSynthTag = (randomSynthTesterTagGen(Amethyne_rand) * 2)+1;//*2 +1 to convert the synth id tag to a odd index!
        
            //as per new rules we are making the synth-tag the X-TAG and the real tag one momentum above the one currently being tested the Y-TAG. This design decision is made under the assumption that its a lot more probable for variables on a higher momentum to be described as a function of lower-momentumv ariables than the other way around, and here indeed we are attempting to describe the authentic as a function of the lower-tier synthetic.
            testingTagManager::synthAndRealRelationTestPair newTestPair(testTagOfVarOneMomentumAbove_ITER->second, randomTesterSynthTag);
            resultVec.push_back(newTestPair);
    }
    
    statusOfTestTagManager = managerStatus::cleared;
    
    return resultVec;
}

//return random test pairs for relationships between authentic variables to be tested.
std::vector<testingTagManager::authenticTestPair> testingTagManager::returnRandomAuthenticTestPairTags(){
    assert(statusOfTestTagManager == managerStatus::createdTestTags);
    
    std::vector<testingTagManager::authenticTestPair> resultVec;
    int numPairsToReturn = (int)realTagsToTestTags.size();
    
    auto  iteratorToFirstVal = realTagsToTestTags.begin();
    std::uniform_int_distribution<uint16_t> randomAuthenticTestTagGen(0, realTagsToTestTags.size()-1);
    for(int u = 0; u < numPairsToReturn; u++){
        auto iteratorToRandomXTag = std::next(iteratorToFirstVal, randomAuthenticTestTagGen(Amethyne_rand));
        auto iteratorToRandomYTag = std::next(iteratorToFirstVal, randomAuthenticTestTagGen(Amethyne_rand));
        
        if(iteratorToRandomXTag == iteratorToRandomYTag){u--; continue;}
        
        resultVec.push_back(testingTagManager::authenticTestPair(iteratorToRandomXTag->second, iteratorToRandomYTag->second));
    }
    
    return resultVec;
}

uint16_t testingTagManager::convertTestSynthTagToTagCorrespondingPositionInBatch(uint16_t tag){
    assert(tag % 2 == 1);//synth tester tag has to be an odd number
    int result = (tag-1)/2;//its position in the synth var test batch
    return result;
}

uint TAG_ASSIGNER::assignTag(variableCategory typeOfVar){
    switch (typeOfVar) {
        case variableCategory::action:
            theTagCounter.action++;
            return theTagCounter.action*4;//since actionTag%4 == 0
            break;
        case variableCategory::metric:
            theTagCounter.metric++;
            return (theTagCounter.metric*4)+1;//since metric is metricTag%4 == 1
            break;
        case variableCategory::synthetic:
            theTagCounter.synthetic++;
            return (theTagCounter.synthetic*4)+2;//since syntheticTag%4 == 2
            break;
        case variableCategory::goal:
            theTagCounter.goal++;
            return (theTagCounter.goal*4)+3;//since goalTag%4 == 3
            break;
            
        default:throw std::invalid_argument("Enum value for action/metric/synthetic variable does not fall within a valid range!");
            break;
    }
}



void Transfer_Manager::transferTestingResultsToColdStorage(){
    auto& testingGround = Nucleus.testingGround;
    
    auto passkey = TESTING_GROUND::passkeyForDatasetTransfer();
    auto groundTestResults = testingGround.returnTestingResults(passkey);//returns vector of sturcts each containing a variable and a span of that variable's datasets where that variable is the x-tag.
    auto& cStorage = Nucleus.coldStorage;

                    std::vector<std::pair<std::vector<synthVarAddon>, uint>> synthAddonsAndTags;//to be filled when synthetic data has been processed
                    std::vector<std::pair<std::span<float>, uint>> correspondingSynthDat;
                    std::unordered_map<uint, std::vector<Dataset>> yTagsAndCorrespondingTestDsets;
                    std::unordered_map<uint, bool> isTestSynthMap;//filled with tags and booleans corresponding to if theyare test synthetics or justrela tags
    for(auto g = groundTestResults.begin(); g != groundTestResults.end(); g++){
        cold_Storage::SYNTH_VAR_MANAGER::newSynthVarPtr potentialSynthPtr; potentialSynthPtr.newSynthPtr = nullptr;//if a synthetic variable is whats being added in this iteration set this pointer to that synth
        bool isTestSynth = !g->correspondingAddons.empty();
        std::optional<int> tagForSynth;//filled if we are dealing with a synth
        if(isTestSynth){ //if this is a test synth thats being dealt with
            
            std::vector<permanentSynthAddon> addonsForSynthetic; addonsForSynthetic.reserve(g->correspondingAddons.size());
            
            //tag assigning and program name taken care of by the synthetic variable manager in cold storage
            std::span<float> synthData = g->spanOfCorrespondingSynthData; assert(synthData.size() > 0);//shouldnt have been cleared by now. logs manager will immediately log data.
            auto isThereIllegalVals = std::find_if(synthData.begin(), synthData.end(), [](float& val){
                return std::isnan(val)||std::isinf(val);
            });
            assert(isThereIllegalVals == synthData.end());
            tagForSynth = Nucleus.tagAssigner.assignTag(variableCategory::synthetic);
            assert(tagForSynth < 65336);//make sure it hasnt overflowed(yet)
            
            synthAddonsAndTags.push_back(std::make_pair(spanToVec(g->correspondingAddons), tagForSynth.value()));
            correspondingSynthDat.push_back(std::make_pair(synthData, tagForSynth.value()));
        }
        for(const auto& dSet : g->datasetsCorrespondingToVar){ //leaves all the datasets sorted nicly by y-tag in the unordered map
            yTagsAndCorrespondingTestDsets.try_emplace(dSet.returnYtag(), std::vector<Dataset>());
            //pushes back a dataset that if g is a synth the dataset has the newly created synth tag else the existing metric tag for its x-tag and a regular tag for y
            yTagsAndCorrespondingTestDsets[dSet.returnYtag()].push_back(Dataset(isTestSynth ? tagForSynth.value() : dSet.returnXtag(), dSet.returnYtag(), dSet.returnRelation()));
        }
        isTestSynthMap.try_emplace(isTestSynth ? tagForSynth.value() : g->tagOfVar, isTestSynth);
        }
    std::unordered_set<uint> validTestVars;//all the variables that actually contribute to expressions
    for(auto& uniqueYdSets : yTagsAndCorrespondingTestDsets){
        //the expression heriarchy should automatically update expressions and add syntehetic variables when it detects new expressions!
        auto resultVec = Nucleus.ExpressionStorage.evalTestDsetsAndAppendSymbolicVars(uniqueYdSets.first, uniqueYdSets.second, synthAddonsAndTags.empty() ? std::nullopt : std::make_optional(synthAddonsAndTags), correspondingSynthDat.empty() ? std::nullopt : std::make_optional(correspondingSynthDat));
        auto dSetPasskey = cold_Storage::TransferManagerPasskey();
        for(const auto& varBoolPair : resultVec){ //all vars in result vec are vars that were tested
            if(varBoolPair.second == true){
                validTestVars.emplace(varBoolPair.first);
                //gets the dataset in the ones tested for this y-tag that contain the valid var's tag
                auto dSetToAppend = *std::find_if(uniqueYdSets.second.begin(), uniqueYdSets.second.end(), [&](Dataset& dSet){return dSet.returnXtag() == varBoolPair.first;});
                cStorage.addDataset(dSetToAppend, dSetPasskey);
            }
        }
    }
    
    auto syntheticPasskey = cold_Storage::SYNTH_VAR_MANAGER::addSyntheticPasskey();
    //these two lambdas could be templated into one. but for the sake of speed we are havign dupes. fix later.
    auto retSynthDat = [&](uint tag){auto datIter = std::find_if(correspondingSynthDat.begin(), correspondingSynthDat.end(), [&](auto spanTagPair){
        return spanTagPair.second == tag;
    });
        assert(datIter != correspondingSynthDat.end()); return datIter->first;
    };
    auto retSynthAddons = [&](uint tag){auto datIter = std::find_if(synthAddonsAndTags.begin(), synthAddonsAndTags.end(), [&](auto addonVecTagPair){
        return addonVecTagPair.second == tag;
    });
        assert(datIter != synthAddonsAndTags.end()); return datIter->first;
    };
    for(const auto& validTestVarTag : validTestVars){
        if(isTestSynthMap.find(validTestVarTag)->second == true){ //synthetic logic only performed for synthetics
            cStorage.synthVarManager.addSyntheticVariable(retSynthAddons(validTestVarTag), validTestVarTag, syntheticPasskey);
            Nucleus.logsManager.addSyntheticTracker(validTestVarTag, retSynthDat(validTestVarTag));
        }
    }
    
    
    /*potentialSynthPtr = cStorage.synthVarManager.addSyntheticVariable(addonsForSynthetic, syntheticPasskey);
    
    Nucleus.logsManager.addSyntheticTracker(potentialSynthPtr.newSynthPtr->returnTag(), synthData);
    
    
    for(int u = 0; u < g->datasetsCorrespondingToVar.size(); u++){
        if(g->datasetsCorrespondingToVar[u].returnRelation() != RelationshipType::null){//only add a dataset that isnt null
            assert(static_cast<uint16_t>(g->datasetsCorrespondingToVar[u].returnRelation()) < static_cast<uint16_t>(RelationshipType::sentinel));//no garbage vals
            
            if(!g->correspondingAddons.empty()){ //only need to do this if what we are dealing with is a synth tester
                //the old dset has the tag of the synthetic corresonding to the place in the batch it was made in rather than the newly assigned gloabl tag. this creates a dset with that updated tag.
                auto& oldDSET = g->datasetsCorrespondingToVar[u];
                Dataset dSetWithUpdatedSynthTag = Dataset(oldDSET.returnXtag(), potentialSynthPtr.newSynthPtr->returnTag(), oldDSET.returnRelation());
                
                cStorage.addDataset(dSetWithUpdatedSynthTag, dSetPasskey);
            }else{
                cStorage.addDataset(g->datasetsCorrespondingToVar[u], dSetPasskey);
            }
        }

        
        //if this is a syntehtic we are dealing with, set tag to the newly assigned tag. else if it was a pre-existing variable simply get its tag from the tag stored in the returned testing groudn reuslts.
        int tagOfSymbolicVar = g->correspondingAddons.empty() ? g->tagOfVar : potentialSynthPtr.newSynthPtr->returnTag();
        Nucleus.ExpressionStorage.appendSymbolicVar(tagOfSymbolicVar, g->datasetsCorrespondingToVar);//append the variable to expression storage as well. it calculates the synmbolic expression for it and stores it.
    }*/
    
    //means it calculated synthetic variables
    if(Nucleus.testingGround.queryMode() == testingGroundMode::exploring){
        cStorage.synthVarManager.updateRangeOfAllSynthVars();//update range of new synthetic variabels as well as old ones with the new datasets that were just derived.
    }
}

void Transfer_Manager::transferAuthentic(std::variant<actionVar, metricVar> authenticVariable){
    cold_Storage::TransferManagerPasskey passkey;
    if(std::holds_alternative<actionVar>(authenticVariable)){
        actionVar theActionVar = std::get<actionVar>(authenticVariable);
        Nucleus.coldStorage.addActionVar(passkey, theActionVar);
            Nucleus.logsManager.addDataTracker(theActionVar.return_program_name());
    }else if(std::holds_alternative<metricVar>(authenticVariable)){
        metricVar theMetricVar = std::get<metricVar>(authenticVariable);
        Nucleus.coldStorage.addMetricVar(passkey, theMetricVar);
            Nucleus.logsManager.addDataTracker(theMetricVar.return_program_name());
    }else{throw std::invalid_argument("Variant doesnt contain an authentic!");}
}

void Transfer_Manager::transferGoal(GoalVariable theGoal){
    cold_Storage::TransferManagerPasskey passkey;
    Nucleus.coldStorage.addGoalVar(passkey, theGoal);
    Nucleus.ExpressionStorage.appendGoal(theGoal.returnTag());
    Nucleus.logsManager.addGoalTracker(theGoal.returnProgramName());
}

