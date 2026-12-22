//
//  RelationshipClassTesting.m
//  RelationshipClassTesting
//
//  Created by AnshuDiya on 11/1/26.
//

#import <XCTest/XCTest.h>
#include "Authentic_Vars_Creation.hpp"
#include "Variable_Gen_Header.hpp"
#include "Symbolic_representation_logic.hpp"
#include "Nucleus.hpp"
#include "Initialization_Data_header.hpp"
#include "SynthAddon_gen.hpp"
#include "TestStorage_Status_logic.hpp"
//#include <symengine/expression.h>
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <iostream>
#include "SynthAddon_gen.hpp"
#include "Equation_Form_Converter.hpp"
#include <random>
#include "Basketball_Launch.hpp"
#include "symengine/lambda_double.h"

@interface RelationshipClassTesting : XCTestCase

@end

@implementation RelationshipClassTesting

struct progNameAndVectorOfData{
    std::string progName;
    std::vector<float> vecOfData;
};

struct logsAndCache{
    std::vector<dataLog> logs;
    std::vector<dataLog> cache;
};

struct domainAndVecOfProgNames{
    domain theDomain;
    std::vector<std::string> theProgramNames;
    domainAndVecOfProgNames(domain providedDomain, std::vector<std::string> providedProgNames): theDomain{providedDomain}, theProgramNames{providedProgNames}{}
};

struct trackerTester{
    static logsAndCache returnDatOfRequestedTracker(std::string program_name){
        auto theTrackerIterator = Nucleus.logsManager.trackerMap.find(program_name);
        if(theTrackerIterator == Nucleus.logsManager.trackerMap.end()){throw std::invalid_argument("No such authentic with requested prog name exists!");}
            logsAndCache returnStruct;
            returnStruct.logs = (theTrackerIterator->second).logs;
            returnStruct.cache = (theTrackerIterator->second).cache;
                return returnStruct;
    };
    static domainAndVecOfProgNames addRequestedVariables(int numActionVariables, int numMetricVariables){//adds variables with a random name and domain. returns the random domain chosen.
        varCreation variableCreator;
        
        std::vector<std::string> progNames; progNames.reserve(numActionVariables + numMetricVariables);
        std::uniform_real_distribution<float> randDomain(50.0f, 200.0f);
                float selectedMinDomain = randDomain(Amethyne_rand);
        domain selectedDomain(selectedMinDomain, selectedMinDomain + 50.0f);
        std::string prefix = "actionTest";
        std::string userAlottedName;
        std::string programName;
        for(int y = 0; y < numActionVariables; y++){
            userAlottedName = prefix + std::to_string(y);
            variableCreator.createAction(userAlottedName, selectedDomain.min, selectedDomain.max);
            programName = Nucleus.coldStorage.returnProgName_given_UserAlottedName(userAlottedName);
            progNames.push_back(programName);
        }
        prefix = "metricTest";
        for(int j = 0; j < numMetricVariables; j++){
            userAlottedName = prefix + std::to_string(j);
            variableCreator.createMetric(userAlottedName, selectedDomain.min, selectedDomain.max);
            programName = Nucleus.coldStorage.returnProgName_given_UserAlottedName(userAlottedName);
            progNames.push_back(programName);
        }
        
        domainAndVecOfProgNames returnStruct(selectedDomain, progNames);
        return returnStruct;
    }
    
    static void simulateBasketballArena(int numTimesToSimulate){
        basketballArena theArena; theArena.goalPos = 100.0f; theArena.goalRadius = 1.0f;
        varCreation variableCreator;
        domain domainOfAngle(0.0f, 1.5707f);
        domain domainOfVelocity(0.0f,20.0f);
        domain domainOfDistFromGoal(0.0f, 1000000.0f);
        
        variableCreator.createAction("angleToShootAt", domainOfAngle.min, domainOfAngle.max);
        variableCreator.createAction("speedToShootAt", domainOfVelocity.min, domainOfVelocity.max);
        //variableCreator.createMetric("yVelocity", domainOfVelocity.min, domainOfVelocity.max);
        //variableCreator.createMetric("xVelocity", domainOfVelocity.min, domainOfVelocity.max);
        variableCreator.addGoal("distanceFromGoal", domainOfDistFromGoal.min, domainOfDistFromGoal.max);
        //variableCreator.createMetric("distanceFromGoal", domainOfDistFromGoal.min, domainOfDistFromGoal.max);
        
        std::uniform_real_distribution<float> angleDistr(domainOfAngle.min, domainOfAngle.max);
        std::uniform_real_distribution<float> speedDistr(domainOfVelocity.min, domainOfVelocity.max);
        
        std::vector<progNameAndDat> basketballData;
        std::string angleVarProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("angleToShootAt");
        std::string velocityProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("speedToShootAt");
        //std::string xVelocityProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("xVelocity");
        //std::string yVelocityProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("yVelocity");
        std::string distFromGoalProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("distanceFromGoal");
        
        for(int i = 0; i < numTimesToSimulate; i++){
            for(int u = 0; u < RelationConstructionMetadata::points_per_var; u++){
                basketballData.clear();
                
                float angleSelected = angleDistr(Amethyne_rand);
                float velocitySelected = speedDistr(Amethyne_rand);
                //float xVel = std::cos(angleSelected)*velocitySelected;
                //float yVel = std::sin(angleSelected)*velocitySelected;
                float distFromGoal = motionCalculation::returnDistFromGoal(angleSelected, velocitySelected, theArena.goalPos, theArena.goalRadius);
                
                basketballData.push_back(progNameAndDat(angleVarProgName, angleSelected));
                basketballData.push_back(progNameAndDat(velocityProgName, velocitySelected));
                //basketballData.push_back(progNameAndDat(xVelocityProgName, xVel));
                //basketballData.push_back(progNameAndDat(yVelocityProgName, yVel));
                basketballData.push_back(progNameAndDat(distFromGoalProgName, distFromGoal));
                
                
                
                
                std::span<progNameAndDat> spanOfDat(basketballData.begin(), basketballData.end());
                Nucleus.logsManager.logDat(spanOfDat);
            }
        }
    }
    
    static void addData(int numPtsToAdd, domain domainOfDat, int numTotalVariables, std::vector<std::string> programNames){ //returns the vector of data it added
            assert(numTotalVariables == programNames.size());
        assert((numPtsToAdd <= RelationConstructionMetadata::points_per_var)&&(numPtsToAdd > 4));
        
        
        float averageDomain = (domainOfDat.max + domainOfDat.min)/2;
        std::uniform_real_distribution<float> randPoints(domainOfDat.min, domainOfDat.max);
        
        std::vector<progNameAndDat> testVec; testVec.reserve(numTotalVariables);
        std::vector<progNameAndVectorOfData> dataVec; dataVec.resize(numTotalVariables);
        
        for(int o = 0; o < numTotalVariables; o++){
            std::uniform_real_distribution<float> randNearConstPoints(averageDomain - (averageDomain * o/2), averageDomain + (averageDomain * o/2));
            
            dataVec[o].vecOfData.resize(numPtsToAdd);
            dataVec[o].progName = programNames[o];
            
            for(int y = 0; y < numPtsToAdd; y++){
                //float randPoint = randPoints(Amethyne_rand);
                float nearConstPoint = randNearConstPoints(Amethyne_rand);
                float linearPoint = nearConstPoint + (10 * y);
                float quadraticPoint = nearConstPoint + (0.5 * y * y);
                
                if(o%10 == 0){
                    dataVec[o].vecOfData[y] = linearPoint;
                }else if(o%5 == 0){
                    dataVec[o].vecOfData[y] = quadraticPoint;
                }else{
                    dataVec[o].vecOfData[y] = nearConstPoint;
                }
                
                
                //dataVec[o].vecOfData[y] = randPoint;
            }
        }
        
        for(int g = 0; g < numPtsToAdd; g++){
            for(int u = 0; u < numTotalVariables;  u++){
                if(g != 0){
                    testVec[u] = progNameAndDat(programNames[u], dataVec[u].vecOfData[g]);//the program names in data vec correspond to testVec.
                }else{
                    testVec.push_back(progNameAndDat(programNames[u], dataVec[u].vecOfData[g]));//the program names in data vec correspond to testVec.
                }
            }
            std::span<progNameAndDat> spanOfTestVec(testVec.begin(), testVec.end());
            Nucleus.logsManager.logDat(spanOfTestVec);
        }
        
        for(int h = 0; h < numTotalVariables; h++){
            logsAndCache theLogsAndCache = returnDatOfRequestedTracker(dataVec[h].progName);
            XCTAssertTrue(theLogsAndCache.logs[3].data == dataVec[h].vecOfData[3]);
        }
    }
};

struct synthVarGenTester{
    struct addonsAndNumAddons{
        std::vector<synthVarAddon> addons;
        numAddonsPerTestSynth numAddonsPerBatch;
    };
    
    static addonsAndNumAddons genTest(uint16_t numVarsToMake){
        std::vector<synthVarAddon> resultVec;//will be filled by the synthetic variable generator
            addonGenPasskey passkey;
        auto numberOfAddonsPerBatch = synthVarGen::createAndWriteSynthVars(numVarsToMake, resultVec, passkey);
        
        addonsAndNumAddons returnStruct; returnStruct.addons = resultVec; returnStruct.numAddonsPerBatch = numberOfAddonsPerBatch;
        
        return returnStruct;
    }
};

struct transferTester{
    static void transferDSetsAndCallSGELS_Y(){
        Nucleus.TransferManager.transferTestingResultsToColdStorage();
    }
};

struct exploringTestingGround_Tester{
    static void generateSyntheticAddonsAndCopyDatIntoTestSlots(){
        
        
        /*auto start = std::chrono::high_resolution_clock::now();
        auto end = std::chrono::high_resolution_clock::now();
        auto elapsedTime = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        std::cout << "\nelapsed time: "; std::cout << elapsedTime;std::cout << "\n";*/
        
            groundsWatchdog::setTestingGroundMode(testingGroundMode::exploring);
            std::vector<subcommands> vecToModify;
            statusUpdaters::ExplorationUpdaters::explorationReference referenceDat;
            
            statusUpdaters::ExplorationUpdaters::generateSyntheticAddons(vecToModify, referenceDat);//statusUpdaters::ExplorationUpdaters::GENERATE_RIGGED_SYNTHETIC_ADDONS(vecToModify, referenceDat);
            statusUpdaters::ExplorationUpdaters::copyRealDataIntoTestTagSlots(vecToModify, referenceDat);
            statusUpdaters::ExplorationUpdaters::initializeMetadata(vecToModify, referenceDat);
        
            statusUpdaters::ExplorationUpdaters::dispatchSynthPreprocessing(vecToModify, referenceDat);
            statusUpdaters::ExplorationUpdaters::initializeDerivedDiffsMtdt(vecToModify, referenceDat);//statusUpdaters::ExplorationUpdaters::initializeRIGGED_DERIVED_DIFFS_MTDT(vecToModify, referenceDat);
            statusUpdaters::ExplorationUpdaters::dispatchRelationEstimation(vecToModify, referenceDat);
            statusUpdaters::ExplorationUpdaters::copyPostProcessingResultsAndPointsToVecs(vecToModify, referenceDat);
            
        
        
            GPU_lieutenant::FIRE_AWAY();
        
        transferTester::transferDSetsAndCallSGELS_Y();
        
            
            auto& theResults = Nucleus.testingGround.Data.results;
            auto isThereRelation = std::find_if(theResults.begin(), theResults.end(), [](Dataset& dSet){
                return dSet.returnRelation() == RelationshipType::quadratic;
            });
            if(isThereRelation != theResults.end()){std::cout << "found quadratic relationship!!! at: ";
                int dist = (int)std::distance(theResults.begin(), isThereRelation); std::cout << dist;}
        
        
        //return  Nucleus.testingGround.Data.testVarsStorage[(2 * RelationConstructionMetadata::points_per_var) +1];
    }
    static void analyzingModeTester(){
        groundsWatchdog::setTestingGroundMode(testingGroundMode::analyzing);
        std::vector<subcommands> vecToModify;
        statusUpdaters::analyzationUpdaters::analyzationReference referenceDat;
        statusUpdaters::analyzationUpdaters::copyVariableDataIntoTestSlots(vecToModify, referenceDat);
        statusUpdaters::analyzationUpdaters::initializeRelationEstimationMetadata(vecToModify, referenceDat);
        statusUpdaters::analyzationUpdaters::dispatchRelationEstimation(vecToModify, referenceDat);
        statusUpdaters::analyzationUpdaters::copyResultsBackToStorage(vecToModify, referenceDat);
        
        GPU_lieutenant::FIRE_AWAY();
    }
};

struct relationConstructionTester{
    static void testCoefficientConstructionWithGenDat(){
        auto& numPts = RelationConstructionMetadata::points_per_var;
        std::vector<float> basketballDistDat; basketballDistDat.reserve(numPts);
        std::vector<float> angleShotAtDat(numPts); std::vector<float> speedShotAtDat(numPts);
        std::vector<float> testSynthDat(numPts);
        std::vector<float> offsetDat(numPts);
        std::vector<float> offsetRealDat(numPts);
        
        std::uniform_real_distribution<float> angleDistr(0.0f, 1.5718f);
        std::uniform_real_distribution<float> speedDistr(0.0f, 10.0f);
        for(int i = 0; i < numPts; i++){
            angleShotAtDat[i] = angleDistr(Amethyne_rand);
            speedShotAtDat[i] = speedDistr(Amethyne_rand);
        }
        //incorrect formula for distance
        for(int i = 0; i < RelationConstructionMetadata::points_per_var; i++){
            float angle = angleShotAtDat[i]; float vel = speedShotAtDat[i];
            //basketballDistDat.push_back((2 * std::sin(angle) * std::powf(vel, 2.0f))/std::abs(gConst));
            basketballDistDat.push_back(angle + 0.01*vel);
        }
        
        for(int i = 0; i < numPts; i++){
            float angle = angleShotAtDat[i]; float vel = speedShotAtDat[i];
            testSynthDat[i] = std::powf(angle, 1.0f) * std::powf(vel, 1.0f);// std::sin(angle)*std::powf(vel, 2.0f);
            
            //testSynthDat[i] = angle;
        }
        for(int i = 0; i < numPts; i++){
            float vel = speedShotAtDat[i];
            offsetDat[i] = vel;
        }
        for(int i = 0; i < numPts; i++){
            float angle = angleShotAtDat[i];
            offsetRealDat[i] = angle;
        }
        tagAndDat distTravelledDat; distTravelledDat.tag = 1;
        std::span<float> spanOfDistTravelled(basketballDistDat.data(), basketballDistDat.size());
        distTravelledDat.theDat = spanOfDistTravelled;
        
        tagAndDat testSynthTagAndDat; testSynthTagAndDat.tag = 2;
        std::span<float> testSynthSpan(testSynthDat.data(), testSynthDat.size());
        testSynthTagAndDat.theDat = testSynthSpan;
        
        tagAndDat offsetTagAndDat; offsetTagAndDat.tag = 4;
        std::span<float> spanOfOffsetDat(offsetDat.begin(), offsetDat.end());
        offsetTagAndDat.theDat = spanOfOffsetDat;
        
        tagAndDat offsetRealDatAndTag; offsetRealDatAndTag.tag = 5;
        std::span<float> offsetRealDatSpan(offsetRealDat.begin(), offsetRealDat.end());
        offsetRealDatAndTag.theDat = offsetRealDatSpan;
        
        std::vector<Dataset> relationDset; relationDset.push_back(Dataset(2, 1, RelationshipType::quadratic));
        std::vector<tagAndDat> tagsAndData = {distTravelledDat, testSynthTagAndDat, offsetTagAndDat, offsetRealDatAndTag};
        
        /*auto timeStart = std::chrono::high_resolution_clock::now();
        for(int e = 0; e < 10; e++){
            Relation_Equation_Constructor::calculateCoefficients(relationDset, tagsAndData, {});
        }
        auto timeEnd = std::chrono::high_resolution_clock::now();
        auto totalTime = std::chrono::duration_cast<std::chrono::nanoseconds>(timeEnd - timeStart);
        totalTime /= 10.0;
        std::cout << totalTime.count();*/
        Relation_Equation_Constructor::calculateCoefficients({Dataset(5, 1, RelationshipType::linear)}, tagsAndData, {Dataset(4, 1, RelationshipType::linear)});
    }
};

- (void)setUp {
    // Put setup code here. This method is called before the invocation of each test method in the class.
}

- (void)tearDown {
    // Put teardown code here. This method is called after the invocation of each test method in the class.
}

/*- (void)testExample {
    // This is an example of a functional test case.
    // Use XCTAssert and related functions to verify your tests produce the correct results.
    std::random_device randDevice;
    std::mt19937 gen(randDevice());
    std::uniform_int_distribution<float> distrib(1.0,9999.0);
    
    std::vector<float> quadraticPolynomial; quadraticPolynomial.resize(300);
    std::vector<float> quadraticPolynomialTwo; quadraticPolynomialTwo.resize(300);
    for(int k = 0; k < 300.0f; k++){
        quadraticPolynomial[k] = std::pow(k,2.1f)+(0.01*distrib(gen));
        quadraticPolynomialTwo[k] = std::pow(2*k, 2.0f);
    }
    //VariableData pol1; pol1.setData(quadraticPolynomial); pol1.tag = 1UL;
    //VariableData pol2; pol2.setData(quadraticPolynomialTwo); pol2.tag = 2UL;
     
    RelationDetector derTester;
    RelationshipType result = derTester.relationReturn(pol1, pol2);
    
    XCTAssertEqual(result, RelationshipType::linear, @"Since both are polynomials, should detect linear relationship");
}*/

- (void)testMetalAbsMin {
    //MetalSetup();
    //execute();
}

-(void)testActionAndMetricCreation{//works
    /*domainAndVecOfProgNames initializerStruct = trackerTester::addRequestedVariables(2, 3);
    trackerTester::addData(128, initializerStruct.theDomain, 5, initializerStruct.theProgramNames);*/
}

-(void)testRelationConstruction{
    //test is broken, needs to use correct substitutions.
    //relationConstructionTester::testCoefficientConstructionWithGenDat();
}

-(void)testBasketballArena{
    for(int i = 0; i < 10000; i++){
        Nucleus = blankNucleusCopy;
        trackerTester::simulateBasketballArena(1);
        exploringTestingGround_Tester::generateSyntheticAddonsAndCopyDatIntoTestSlots();
        std::cout << "\nCurrentIteration: ";std::cout << i;
    }
}

-(void)testAddonGen{
    
    
    //exploringTestingGround_Tester::generateSyntheticAddonsAndCopyDatIntoTestSlots();
    /*[self measureBlock:^{
    }];*/
    //exploringTestingGround_Tester::analyzingModeTester();
}



- (void)testPerformanceExample {
    // This is an example of a performance test case.
    /*[self measureBlock:^{
        // Put the code you want to measure the time of here.
    }];*/
}

@end
