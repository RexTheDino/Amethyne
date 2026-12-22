//
//  Authentic_Vars_Creation.cpp
//  Amethyne
//
//  Created by AnshuDiya on 11/3/26.
//


#include "Authentic_Vars_Creation.hpp"
#include "Transfer_Manager.hpp"
#include "Nucleus.hpp"


GoalVariable::GoalVariable(std::string theNameOfGoal, std::string progNameOfGoal, uint16_t tagOfGoal, domain theRangeOfGoal): rangeOfGoal{theRangeOfGoal}, tag{tagOfGoal}, nameOfGoal{theNameOfGoal}, program_name{progNameOfGoal}{}

uint16_t GoalVariable::returnTag() const{return tag;}
std::string GoalVariable::returnProgramName() const{return program_name;}
std::string GoalVariable::returnUserAlottedName(){return nameOfGoal;}
domain GoalVariable::returnRange(){return rangeOfGoal;}


void varCreation::createAction(std::string nameOfVar, float minDomain, float maxDomain){
    variableCategory typeOfVar = variableCategory::action;
    uint16_t tag = Nucleus.tagAssigner.assignTag(typeOfVar);
    std::string prog_name = synthetic_parser::varNameReturn(tag);
    domain derDomain(minDomain, maxDomain);
    
    actionVar derAction(nameOfVar, tag, derDomain, prog_name);
    Nucleus.TransferManager.transferAuthentic(derAction);
}
void varCreation::createMetric(std::string metric_name, float minRange, float maxRange){
    variableCategory typeOfVar = variableCategory::metric;
    uint16_t tag = Nucleus.tagAssigner.assignTag(typeOfVar);
    std::string prog_name = synthetic_parser::varNameReturn(tag);
    domain derDomain(minRange, maxRange);
    
    metricVar derMetric(metric_name, tag, derDomain, prog_name);
    Nucleus.TransferManager.transferAuthentic(derMetric);
}

void varCreation::addGoal(std::string nameOfGoal, float minVal, float maxVal){
    auto tagOfGoal = Nucleus.tagAssigner.assignTag(variableCategory::goal);
    std::string progNameOfGoal = synthetic_parser::varNameReturn(tagOfGoal);
    domain rangeOfGoal(minVal, maxVal);
    GoalVariable gVar = GoalVariable(nameOfGoal, progNameOfGoal, tagOfGoal, rangeOfGoal);
    Nucleus.TransferManager.transferGoal(gVar);
}

