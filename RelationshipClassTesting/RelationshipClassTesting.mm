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
#include "Spring-boxing_LOGIC.hpp"

#include "MLPACK_TESTER.hpp"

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

struct progNamesAndTestDat{
    
    std::vector<double> fittedAngleDat;
    std::vector<double> fittedVelocityDat;
    std::vector<double> fittedGoalDistDat;
    
    std::vector<double> testDatAngle;
    std::vector<double> testDatVel;
    std::vector<double> testDatGoal;
    std::array<std::string, 3> progNames;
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
    
    static progNamesAndTestDat simulateBasketballArena(int numTimesToSimulate, std::string nameOfGoal, std::string nameOfAngle, std::string nameOfVel){
        basketballArena theArena; theArena.goalPos = 43.0f; theArena.goalRadius = 1.0f;
        varCreation variableCreator;
        domain domainOfAngle(0.0f, 1.5707f);
        domain domainOfVelocity(0.0f,20.0f);
        domain domainOfDistFromGoal(0.0f, 1000000.0f);
        
        progNamesAndTestDat returnStruct;
        returnStruct.fittedAngleDat.resize(RelationConstructionMetadata::points_per_var);
        returnStruct.fittedVelocityDat.resize(RelationConstructionMetadata::points_per_var);
        returnStruct.fittedGoalDistDat.resize(RelationConstructionMetadata::points_per_var);
        
        variableCreator.createAction(nameOfAngle, domainOfAngle.min, domainOfAngle.max);
        variableCreator.createAction(nameOfVel, domainOfVelocity.min, domainOfVelocity.max);
        //variableCreator.createMetric("yVelocity", domainOfVelocity.min, domainOfVelocity.max);
        //variableCreator.createMetric("xVelocity", domainOfVelocity.min, domainOfVelocity.max);
        variableCreator.addGoal(nameOfGoal, domainOfDistFromGoal.min, domainOfDistFromGoal.max);
        //variableCreator.createMetric("distanceFromGoal", domainOfDistFromGoal.min, domainOfDistFromGoal.max);
        
        std::uniform_real_distribution<float> angleDistr(domainOfAngle.min, domainOfAngle.max);
        std::uniform_real_distribution<float> speedDistr(domainOfVelocity.min, domainOfVelocity.max);
        
        std::vector<progNameAndDat> basketballData;
        std::string angleVarProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName(nameOfAngle);
        std::string velocityProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName(nameOfVel);
        //std::string xVelocityProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("xVelocity");
        //std::string yVelocityProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("yVelocity");
        std::string distFromGoalProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName(nameOfGoal);
        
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
                
                returnStruct.fittedAngleDat[u] = angleSelected;
                returnStruct.fittedVelocityDat[u] = velocitySelected;
                returnStruct.fittedGoalDistDat[u] = distFromGoal;
            }
        }
        returnStruct.progNames = {distFromGoalProgName, angleVarProgName, velocityProgName};
        for(int u = 0; u < RelationConstructionMetadata::points_per_var; u++){
            float angle = angleDistr(Amethyne_rand);
            float vel = speedDistr(Amethyne_rand);
            float distFromGoal = motionCalculation::returnDistFromGoal(angle, vel, theArena.goalPos, theArena.goalRadius);
            returnStruct.testDatAngle.push_back(angle);
            returnStruct.testDatVel.push_back(vel);
            returnStruct.testDatGoal.push_back(distFromGoal);
        }
        return returnStruct;
    }
    
    static void simulateSpringBoxer(){
        springSimulator sim;
        double punchSpeed = 2.0;
        double gloveMass = 1.0;
        double springConst = 40.0;
        double springMass = 0.1;
        double datSize = RelationConstructionMetadata::points_per_var;
        dataStruct generatedDat = sim.generateSpringDat(punchSpeed, gloveMass, springConst, springMass, datSize);
        
        varCreation varCreator;
        varCreator.addGoal("Max_Displacement", 0.0f, 1000.0f);
        varCreator.createMetric("timeBetweenHits", 0.01, 100.0);
        
        std::vector<progNameAndDat> springBoxerDat;
        std::string displProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("Max_Displacement");
        std::string timeProgName = Nucleus.coldStorage.returnProgName_given_UserAlottedName("timeBetweenHits");
        for(int i = 0; i < datSize; i++){
            springBoxerDat.push_back(progNameAndDat(displProgName, generatedDat.maxDisplacement[i]));
            springBoxerDat.push_back(progNameAndDat(timeProgName, generatedDat.timeBetweenHits[i]));
            
            std::span<progNameAndDat> spanOfDat(springBoxerDat.begin(), springBoxerDat.end());
            Nucleus.logsManager.logDat(spanOfDat);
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
    std::string goalName = "distFromGoal";
    std::string angleName = "angle";
    std::string velName = "velocity";
    for(int i = 0; i < 100; i++){
        Nucleus = blankNucleusCopy;
        progNamesAndTestDat results = trackerTester::simulateBasketballArena(1, goalName, angleName, velName);
        exploringTestingGround_Tester::generateSyntheticAddonsAndCopyDatIntoTestSlots();
        
        using namespace SymEngine;
        if(!Nucleus.ExpressionStorage.returnStoredMomenti().empty() && !(Nucleus.ExpressionStorage.returnStoredMomenti())[0].returnSpanOfExpressions().empty()){
            auto& storage = Nucleus.ExpressionStorage;
            map_basic_basic subsMap;
            RCP<const Basic> exprForGoal = storage.returnExprForVar(results.progNames[0]);
            auto freedSyms = free_symbols(*exprForGoal);
            for(const auto& sym : freedSyms){
                subsMap[sym] = storage.returnExprForVar(sym->__str__());
            }
            exprForGoal = exprForGoal->subs(subsMap);
            
            auto baseSymbols = free_symbols(*exprForGoal);
            vec_basic syms;
            bool containsAngleOnly = true;
            for(const auto& baseSym : baseSymbols){if(Nucleus.coldStorage.returnUserAlottedName_givenSymbol(baseSym) == angleName){syms.push_back(baseSym);}}
            for(const auto& baseSym : baseSymbols){if(Nucleus.coldStorage.returnUserAlottedName_givenSymbol(baseSym) == velName){
                syms.push_back(baseSym);
                if(syms.size() == 1){containsAngleOnly = false;}
            }}
            LambdaRealDoubleVisitor visitor;
            visitor.init(syms, *exprForGoal);
            
            double squaredError = 0.0;
            for(int k = 0; k < results.testDatGoal.size(); k++){
                std::vector<double> initDat(syms.size());
                if(syms.size() == 2){
                    initDat[0] = results.testDatAngle[k];
                    initDat[1] = results.testDatVel[k];
                }else{
                    initDat[0] = containsAngleOnly ? results.testDatAngle[k] : results.testDatVel[k];
                }
                
                double error = (double)results.testDatGoal[k] - visitor.call(initDat);
                squaredError += error * error;
            }
            
            double RMSE = std::sqrt((squaredError / results.testDatGoal.size()));
            std::cout << "\n\n\n" << "RMSE with random-gen'd test dat: " << RMSE << "\n\n\n";
            
            std::vector<std::vector<double>> inputVecs = {results.fittedAngleDat, results.fittedVelocityDat};
            std::vector<double> feedbackVec = results.fittedGoalDistDat;
            std::vector<std::vector<double>> actionsToTestWith = {results.testDatAngle, results.testDatVel};
            std::vector<double> observedResultsToTestWith = results.testDatGoal;
            
            actionsToTestWith[0][0] = 0.785;
            actionsToTestWith[1][0] = 20.0;
            
            double goalDistMin, goalDistMax;
            goalDistMin = goalDistMax = observedResultsToTestWith[0];
            for(const auto& dat : observedResultsToTestWith){
                goalDistMin = std::min(goalDistMin, dat);
                goalDistMax = std::max(goalDistMax, dat);
            }
            double rangeOfGoalDist = goalDistMax - goalDistMin;
            
            auto normalizeDat = [&](std::vector<double>& datToNormalize){
                double min, max;
                min = max = datToNormalize[0];
                for(const auto& dat : datToNormalize){
                    min = dat < min ? dat : min;
                    max = dat > max ? dat : max;
                }
                
                double range = max - min;
                for(auto& pointToNormalize : datToNormalize){
                    pointToNormalize = (2.0 * ((pointToNormalize - min)/range)) -1.0;
                }
            };
            
            for(auto& inputVec : inputVecs){
                normalizeDat(inputVec);
            }
            normalizeDat(feedbackVec);
            for(auto& derActionVec : actionsToTestWith){normalizeDat(derActionVec);}
            normalizeDat(observedResultsToTestWith);
            
            neuralNetworkTester competitor;
            auto predictions = competitor.returnModelPredictions(inputVecs, feedbackVec, actionsToTestWith, observedResultsToTestWith);
            
            double modelSquaredError = 0.0f;
            for(int b = 0; b < observedResultsToTestWith.size(); b++){
                double error = observedResultsToTestWith[b] - predictions[b];
                modelSquaredError += error * error;
            }
            modelSquaredError /= observedResultsToTestWith.size();
            double modelRMSE = std::sqrt(modelSquaredError) * (rangeOfGoalDist / 2.0);
            
            std::vector<double> idealizedDat = {0.785, 20.0};
            double idealizedResult = visitor.call(idealizedDat);
            double actual = motionCalculation::returnDistFromGoal(0.785, 20.0, 43.0, 1.0);
            
            double modelIdealizedPrediction = predictions[0];
            
            std::cout << "\n\n\n" << "RMSE OF NEURAL NETWORK: " << modelRMSE << "\n\n\n";
            if(std::abs(modelIdealizedPrediction - idealizedResult) < 0.1 * (std::abs(modelIdealizedPrediction - idealizedResult))){
                std::cout << "DAMN! THATS A GOOD RESULT. AMETHYNE RESULT: " << idealizedResult - modelIdealizedPrediction << "NN RESULT : " << modelIdealizedPrediction - idealizedResult;
                std::cout.flush();
                std::string e;
                std::cin >> e;
            }
        }
        
        std::cout << "\nCurrentIteration: " << i;
    }
    Nucleus = blankNucleusCopy;
}

-(void)testSpringBoxer{
    for(int i = 0; i < 1000000; i++){
        Nucleus = blankNucleusCopy;
        trackerTester::simulateSpringBoxer();
        exploringTestingGround_Tester::generateSyntheticAddonsAndCopyDatIntoTestSlots();
        std::cout << "\nCurrentIteration: " << i;
    }
    Nucleus = blankNucleusCopy;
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
