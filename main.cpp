#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <sstream>
#include <cstring>

using namespace std;

struct Submission {
    string problem;
    string status;
    int time;

    Submission(string p, string s, int t) : problem(p), status(s), time(t) {}
};

struct ProblemStatus {
    int wrongAttempts;
    bool solved;
    int solveTime;
    int frozenSubmissions;

    ProblemStatus() : wrongAttempts(0), solved(false), solveTime(0), frozenSubmissions(0) {}
};

struct Team {
    string name;
    map<string, ProblemStatus> problems;
    vector<Submission> submissions;
    int solvedCount;
    int totalPenalty;
    bool frozen;

    Team(string n) : name(n), solvedCount(0), totalPenalty(0), frozen(false) {}
};

struct Competition {
    bool started;
    bool ended;
    int duration;
    int problemCount;
    bool frozen;
    map<string, Team*> teams;
    vector<Team*> teamOrder;

    Competition() : started(false), ended(false), duration(0), problemCount(0), frozen(false) {}
};

Competition comp;
vector<string> problemNames;

bool compareTeams(const Team* a, const Team* b) {
    if (a->solvedCount != b->solvedCount) {
        return a->solvedCount > b->solvedCount;
    }

    if (a->totalPenalty != b->totalPenalty) {
        return a->totalPenalty < b->totalPenalty;
    }

    vector<int> aTimes, bTimes;
    for (auto& prob : problemNames) {
        auto aIt = a->problems.find(prob);
        if (aIt != a->problems.end() && aIt->second.solved) {
            aTimes.push_back(aIt->second.solveTime);
        }

        auto bIt = b->problems.find(prob);
        if (bIt != b->problems.end() && bIt->second.solved) {
            bTimes.push_back(bIt->second.solveTime);
        }
    }

    sort(aTimes.rbegin(), aTimes.rend());
    sort(bTimes.rbegin(), bTimes.rend());

    for (size_t i = 0; i < min(aTimes.size(), bTimes.size()); i++) {
        if (aTimes[i] != bTimes[i]) {
            return aTimes[i] < bTimes[i];
        }
    }

    return a->name < b->name;
}

void updateTeamStats(Team* team) {
    team->solvedCount = 0;
    team->totalPenalty = 0;

    for (auto& prob : problemNames) {
        if (team->problems[prob].solved) {
            team->solvedCount++;
            team->totalPenalty += team->problems[prob].wrongAttempts * 20 + team->problems[prob].solveTime;
        }
    }
}

void addTeam(const string& teamName) {
    if (comp.started) {
        cout << "[Error]Add failed: competition has started.\n";
        return;
    }

    if (comp.teams.find(teamName) != comp.teams.end()) {
        cout << "[Error]Add failed: duplicated team name.\n";
        return;
    }

    Team* newTeam = new Team(teamName);
    comp.teams[teamName] = newTeam;
    comp.teamOrder.push_back(newTeam);
    cout << "[Info]Add successfully.\n";
}

void startCompetition(int duration, int problemCount) {
    if (comp.started) {
        cout << "[Error]Start failed: competition has started.\n";
        return;
    }

    comp.started = true;
    comp.duration = duration;
    comp.problemCount = problemCount;

    problemNames.clear();
    for (int i = 0; i < problemCount; i++) {
        problemNames.push_back(string(1, 'A' + i));
    }

    for (auto& team : comp.teamOrder) {
        for (auto& prob : problemNames) {
            team->problems[prob] = ProblemStatus();
        }
    }

    cout << "[Info]Competition starts.\n";
}

void submit(const string& problem, const string& teamName, const string& status, int time) {
    Team* team = comp.teams[teamName];
    team->submissions.emplace_back(problem, status, time);

    if (!comp.frozen || team->problems[problem].solved) {
        if (status == "Accepted" && !team->problems[problem].solved) {
            team->problems[problem].solved = true;
            team->problems[problem].solveTime = time;
        } else if (!team->problems[problem].solved) {
            team->problems[problem].wrongAttempts++;
        }
        updateTeamStats(team);
    } else {
        team->problems[problem].frozenSubmissions++;
    }
}

void flushScoreboard() {
    cout << "[Info]Flush scoreboard.\n";
}

void freezeScoreboard() {
    if (comp.frozen) {
        cout << "[Error]Freeze failed: scoreboard has been frozen.\n";
        return;
    }

    comp.frozen = true;
    cout << "[Info]Freeze scoreboard.\n";
}

void scrollScoreboard() {
    if (!comp.frozen) {
        cout << "[Error]Scroll failed: scoreboard has not been frozen.\n";
        return;
    }

    cout << "[Info]Scroll scoreboard.\n";

    vector<Team*> sortedTeams = comp.teamOrder;
    sort(sortedTeams.begin(), sortedTeams.end(), compareTeams);

    for (size_t i = 0; i < sortedTeams.size(); i++) {
        cout << sortedTeams[i]->name << " " << (i + 1) << " " << sortedTeams[i]->solvedCount
             << " " << sortedTeams[i]->totalPenalty;

        for (auto& prob : problemNames) {
            cout << " ";
            if (sortedTeams[i]->problems[prob].solved) {
                if (sortedTeams[i]->problems[prob].wrongAttempts == 0) {
                    cout << "+";
                } else {
                    cout << "+" << sortedTeams[i]->problems[prob].wrongAttempts;
                }
            } else if (sortedTeams[i]->problems[prob].wrongAttempts > 0) {
                cout << "-" << sortedTeams[i]->problems[prob].wrongAttempts;
            } else {
                cout << ".";
            }
        }
        cout << "\n";
    }

    vector<pair<Team*, string>> frozenProblems;
    for (auto& team : sortedTeams) {
        for (auto& prob : problemNames) {
            if (!team->problems[prob].solved && team->problems[prob].frozenSubmissions > 0) {
                frozenProblems.emplace_back(team, prob);
            }
        }
    }

    while (!frozenProblems.empty()) {
        Team* lowestTeam = nullptr;
        string lowestProb;
        int lowestRank = -1;

        for (auto& fp : frozenProblems) {
            auto it = find(sortedTeams.begin(), sortedTeams.end(), fp.first);
            int rank = distance(sortedTeams.begin(), it);

            if (lowestRank == -1 || rank > lowestRank) {
                lowestRank = rank;
                lowestTeam = fp.first;
                lowestProb = fp.second;
            }
        }

        vector<Submission> relevantSubmissions;
        for (auto& sub : lowestTeam->submissions) {
            if (sub.problem == lowestProb && sub.time > 0) {
                relevantSubmissions.push_back(sub);
            }
        }

        bool wasAccepted = false;
        for (auto& sub : relevantSubmissions) {
            if (sub.status == "Accepted") {
                wasAccepted = true;
                lowestTeam->problems[lowestProb].solved = true;
                lowestTeam->problems[lowestProb].solveTime = sub.time;
                break;
            } else {
                lowestTeam->problems[lowestProb].wrongAttempts++;
            }
        }

        int oldRank = -1, newRank = -1;
        updateTeamStats(lowestTeam);

        vector<Team*> oldOrder = sortedTeams;
        sort(sortedTeams.begin(), sortedTeams.end(), compareTeams);

        for (size_t i = 0; i < oldOrder.size(); i++) {
            if (oldOrder[i] == lowestTeam) {
                oldRank = i + 1;
                break;
            }
        }

        for (size_t i = 0; i < sortedTeams.size(); i++) {
            if (sortedTeams[i] == lowestTeam) {
                newRank = i + 1;
                break;
            }
        }

        if (oldRank != newRank) {
            cout << lowestTeam->name << " " << oldOrder[oldRank - 1]->name
                 << " " << lowestTeam->solvedCount << " " << lowestTeam->totalPenalty << "\n";
        }

        frozenProblems.clear();
        for (auto& team : sortedTeams) {
            for (auto& prob : problemNames) {
                if (!team->problems[prob].solved && team->problems[prob].frozenSubmissions > 0) {
                    frozenProblems.emplace_back(team, prob);
                }
            }
        }
    }

    comp.frozen = false;

    for (size_t i = 0; i < sortedTeams.size(); i++) {
        cout << sortedTeams[i]->name << " " << (i + 1) << " " << sortedTeams[i]->solvedCount
             << " " << sortedTeams[i]->totalPenalty;

        for (auto& prob : problemNames) {
            cout << " ";
            if (sortedTeams[i]->problems[prob].solved) {
                if (sortedTeams[i]->problems[prob].wrongAttempts == 0) {
                    cout << "+";
                } else {
                    cout << "+" << sortedTeams[i]->problems[prob].wrongAttempts;
                }
            } else if (sortedTeams[i]->problems[prob].wrongAttempts > 0) {
                cout << "-" << sortedTeams[i]->problems[prob].wrongAttempts;
            } else {
                cout << ".";
            }
        }
        cout << "\n";
    }
}

void queryRanking(const string& teamName) {
    if (comp.teams.find(teamName) == comp.teams.end()) {
        cout << "[Error]Query ranking failed: cannot find the team.\n";
        return;
    }

    cout << "[Info]Complete query ranking.\n";

    if (comp.frozen) {
        cout << "[Warning]Scoreboard is frozen. The ranking may be inaccurate until it were scrolled.\n";
    }

    vector<Team*> sortedTeams = comp.teamOrder;
    sort(sortedTeams.begin(), sortedTeams.end(), compareTeams);

    int rank = 0;
    for (size_t i = 0; i < sortedTeams.size(); i++) {
        if (sortedTeams[i]->name == teamName) {
            rank = i + 1;
            break;
        }
    }

    cout << teamName << " NOW AT RANKING " << rank << "\n";
}

void querySubmission(const string& teamName, const string& problem, const string& status) {
    if (comp.teams.find(teamName) == comp.teams.end()) {
        cout << "[Error]Query submission failed: cannot find the team.\n";
        return;
    }

    cout << "[Info]Complete query submission.\n";

    Team* team = comp.teams[teamName];
    Submission* lastMatch = nullptr;

    for (auto it = team->submissions.rbegin(); it != team->submissions.rend(); ++it) {
        bool probMatch = (problem == "ALL" || it->problem == problem);
        bool statusMatch = (status == "ALL" || it->status == status);

        if (probMatch && statusMatch) {
            lastMatch = &(*it);
            break;
        }
    }

    if (!lastMatch) {
        cout << "Cannot find any submission.\n";
    } else {
        cout << teamName << " " << lastMatch->problem << " " << lastMatch->status << " " << lastMatch->time << "\n";
    }
}

int main() {
    string line;

    while (getline(cin, line)) {
        if (line.empty()) continue;

        stringstream ss(line);
        string command;
        ss >> command;

        if (command == "ADDTEAM") {
            string teamName;
            ss >> teamName;
            addTeam(teamName);
        } else if (command == "START") {
            string dummy;
            int duration, problemCount;
            ss >> dummy >> duration >> dummy >> problemCount;
            startCompetition(duration, problemCount);
        } else if (command == "SUBMIT") {
            string problem, dummy1, teamName, dummy2, status, dummy3;
            int time;
            ss >> problem >> dummy1 >> teamName >> dummy2 >> status >> dummy3 >> time;
            submit(problem, teamName, status, time);
        } else if (command == "FLUSH") {
            flushScoreboard();
        } else if (command == "FREEZE") {
            freezeScoreboard();
        } else if (command == "SCROLL") {
            scrollScoreboard();
        } else if (command == "QUERY_RANKING") {
            string teamName;
            ss >> teamName;
            queryRanking(teamName);
        } else if (command == "QUERY_SUBMISSION") {
            string teamName, dummy, problem, status;
            ss >> teamName >> dummy >> problem >> dummy >> status;
            querySubmission(teamName, problem, status);
        } else if (command == "END") {
            cout << "[Info]Competition ends.\n";
            break;
        }
    }

    return 0;
}