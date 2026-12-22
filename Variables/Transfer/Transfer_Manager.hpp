//
//  Transfer_Manager.hpp
//  Amethyne
//
//  Created by AnshuDiya on 11/9/26.
//
#pragma once


#include <unordered_map>
#include "Var_Storage.hpp"

struct transferTester;

class testingGround;

class GoalVariable;


class testingTagManager{
    enum class managerStatus{
        cleared,
        createdTestTags
        //add more if needed and also implement checks int he functions below later
    };inline static managerStatus statusOfTestTagManager;
    std::unordered_map<uint16_t, uint16_t> realTagsToTestTags;//key--real variable tag, value-- its test tag counterpart
    struct synthAndRealRelationTestPair{
    private:
        uint16_t testTag;//tagX-- has been switched aorund as per new rules
        uint16_t realTag;//tagY--has been switched aorund as per new rules
    public:
        synthAndRealRelationTestPair(uint16_t assignedRealTag, uint16_t assignedSynthTestTag);//checks if the tag is even and odd for safety
        uint16_t returnX_Tag();
        uint16_t returnY_Tag();
    };
    struct authenticTestPair{ //consists of purely authentic variables, no synthetic tester counterpart
    private:
        uint16_t tagX;
        uint16_t tagY;
    public:
        authenticTestPair(uint16_t assignedX_tag, uint16_t assignedY_tag);
        uint16_t returnX_tag();
        uint16_t returnY_tag();
    };
    public:
    void createTestTags();//for every single currently existing variable, creates a test tag for them and stores it. clears previously stored tags.
    uint16_t realTagToTestTag(uint16_t realTag);//give a real tag and returns currently stored test tag for that real tag.
    
    //unordered map of key--test tag, value-- real tag
    std::unordered_map<uint16_t, uint16_t> mapOftestTagsToRealTags();
    uint16_t convertTestSynthTagToTagCorrespondingPositionInBatch(uint16_t tag);//does (tag-1)/2
    std::vector<synthAndRealRelationTestPair> returnRandomSynthTestPairTags(uint16_t momentumSynthTagsWereGeneratedAt);
    std::vector<authenticTestPair> returnRandomAuthenticTestPairTags();
};

struct tagCounters{
    int metric = 0;
    int action = 0;
    int synthetic = 0;
    int goal = 0;
};
class TAG_ASSIGNER{
    tagCounters theTagCounter;
public:
    testingTagManager testTagManager;
    uint assignTag(variableCategory typeOfVar);
};

//responsible for the bridge between testingGround and coldStorage as well as updating the symbolic variables while they're being transferred! also assings TAGS.
//how tags work is tag%3==0 tags are reserved for action variables
//tag%3==1 tags are reserved for metric variables
//and finally tag%3==2 tags are reserved for synthetic variables
//this way there are ZERO shared tags across variables! even synthetic addons meant for testing only contain tags as a reference to what existing variables they modify!
class Transfer_Manager{
    friend struct transferTester;
    class testingGroundsPasskey{
        friend struct transferTester;
        
        friend class testingGround;
        testingGroundsPasskey() = default;
    };
    
    void transferTestingResultsToColdStorage();
    
public:
    void transferAuthentic(std::variant<actionVar, metricVar> authenticVariable);
    void transferGoal(GoalVariable theGoal);
};

