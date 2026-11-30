#include "legacy_pihk3.h"

namespace legacy {

namespace {

// Nachbildung von Qt 6 qRound(double)
int qRound(double d)
{
    return d >= 0.0 ? int(d + 0.5) : int(d - double(int(d - 1)) + 0.5) + int(d - 1);
}

struct MW {
    Zustand s;
    // Zustand der Radiobuttons/Labels während writeResults()
    int radioChecked = 0;
    int labelPointsT21 = 0;
    int label_t21 = 0, label_t22 = 0, label_t23 = 0, label_t24 = 0;

    int t11() { return s.ga0; }
    int t21(int exam = -1)
    {
        if (exam == -1)
            return qRound((double(s.doku) + double(s.prfg)) / 2.0);
        return qRound((double(s.doku) + exam) / 2.0);
    }
    int t22(int mueergpr = -1)
    {
        if (mueergpr != -1)
            return qRound((double(s.ga1) * 2.0 + mueergpr) / 3.0);
        return s.ga1;
    }
    int t23(int mueergpr = -1)
    {
        if (mueergpr != -1)
            return qRound((double(s.ga2) * 2.0 + mueergpr) / 3.0);
        return qRound(double(s.ga2));
    }
    int t24(int mueergpr = -1)
    {
        if (mueergpr != -1)
            return qRound((double(s.wiso) * 2.0 + mueergpr) / 3.0);
        return s.wiso;
    }
    int t2(int nr, int mueergpr)
    {
        switch (nr) {
        case 0: return qRound((5.0 * t21() + t22() + t23() + t24()) / 8.0);
        case 1: return qRound((5.0 * t21() + t22(mueergpr) + t23() + t24()) / 8.0);
        case 2: return qRound((5.0 * t21() + t22() + t23(mueergpr) + t24()) / 8.0);
        case 3: return qRound((5.0 * t21() + t22() + t23() + t24(mueergpr)) / 8.0);
        default: return qRound((5.0 * t21() + t22() + t23() + t24()) / 8.0);
        }
    }
    int calcAll(int epnr, int mueergpr)
    {
        int pointsAll = 0;
        int pointst1 = s.ga0;
        switch (epnr) {
        case 0: pointsAll = qRound((pointst1 * 2 + t21() * 5 + t22() + t23() + t24()) / 10.0); break;
        case 1: pointsAll = qRound((pointst1 * 2 + t21() * 5 + t22(mueergpr) + t23() + t24()) / 10.0); break;
        case 2: pointsAll = qRound((pointst1 * 2 + t21() * 5 + t22() + t23(mueergpr) + t24()) / 10.0); break;
        case 3: pointsAll = qRound((pointst1 * 2 + t21() * 5 + t22() + t23() + t24(mueergpr)) / 10.0); break;
        default: break;
        }
        return pointsAll;
    }
    int hasPassedExamination()
    {
        int retVal = 0, cnt = 0;
        int pb11 = s.ga0;
        int pb21 = label_t21, pb22 = label_t22, pb23 = label_t23, pb24 = label_t24;
        if (pb21 < 30 || pb22 < 30 || pb23 < 30 || pb24 < 30)
            retVal += 1;
        if (pb21 < 50) cnt++;
        if (pb22 < 50) cnt++;
        if (pb23 < 50) cnt++;
        if (pb24 < 50) cnt++;
        if (cnt > 1)
            retVal += 2;
        if (qRound((5.0 * pb21 + pb22 + pb23 + pb24) / 8.0) < 50)
            retVal += 4;
        if (qRound((pb11 * 2.0 + pb21 * 5.0 + pb22 + pb23 + pb24) / 10.0) < 50)
            retVal += 8;
        return retVal;
    }
    bool couldPass(int nr = 0)
    {
        int cnt = 0;
        int pb21 = labelPointsT21;
        int pb22 = s.ga1, pb23 = s.ga2, pb24 = s.wiso;
        switch (nr) {
        case 1: pb22 = qRound((pb22 * 2.0 + 100.0) / 3.0); break;
        case 2: pb23 = qRound((pb23 * 2.0 + 100.0) / 3.0); break;
        case 3: pb24 = qRound((pb24 * 2.0 + 100.0) / 3.0); break;
        default: break;
        }
        if (pb21 < 30 || pb22 < 30 || pb23 < 30 || pb24 < 30)
            return false;
        if (pb21 < 50) cnt++;
        if (pb22 < 50) cnt++;
        if (pb23 < 50) cnt++;
        if (pb24 < 50) cnt++;
        if (cnt > 1)
            return false;
        if (qRound((5.0 * pb21 + pb22 + pb23 + pb24) / 8.0) < 50)
            return false;
        if (qRound((t11() * 2.0 + pb21 * 5.0 + pb22 + pb23 + pb24) / 10.0) < 50)
            return false;
        return true;
    }
    bool checkMAllowed()
    {
        int ga1 = s.ga1, ga2 = s.ga2, wiso = s.wiso;
        if (couldPass())
            return false;
        if (couldPass(1) && ga1 < 50) return true;
        if (couldPass(2) && ga2 < 50) return true;
        if (couldPass(3) && wiso < 50) return true;
        return false;
    }
    bool passedSimExamination(int t11, int t21, int t22, int t23, int t24)
    {
        int cnt = 0;
        if (t21 < 30 || t22 < 30 || t23 < 30 || t24 < 30)
            return false;
        if (t21 < 50) cnt++;
        if (t22 < 50) cnt++;
        if (t23 < 50) cnt++;
        if (t24 < 50) cnt++;
        if (cnt > 1)
            return false;
        if (qRound((5.0 * t21 + t22 + t23 + t24) / 8.0) < 50)
            return false;
        if (qRound((t11 * 2.0 + t21 * 5.0 + t22 + t23 + t24) / 10.0) < 50)
            return false;
        return true;
    }

    std::vector<SimEintrag> fillPRFG(int nr, int points)
    {
        std::vector<SimEintrag> list;
        int a, b, g;
        std::string aGrade = getGrade(0), bGrade = getGrade(0), gGrade = getGrade(0);
        bool passedOld = false, passed = false;
        for (int i = 0; i <= 100; i++) {
            a = t21(i);
            switch (nr) {
            case 1:
                b = qRound((5.0 * a + t22(points) + t23() + t24()) / 8.0);
                g = qRound((t11() * 2.0 + a * 5.0 + t22(points) + t23() + t24()) / 10.0);
                passed = passedSimExamination(t11(), a, t22(points), t23(), t24());
                break;
            case 2:
                b = qRound((5.0 * a + t22() + t23(points) + t24()) / 8.0);
                g = qRound((t11() * 2.0 + a * 5.0 + t22() + t23(points) + t24()) / 10.0);
                passed = passedSimExamination(t11(), a, t22(), t23(points), t24());
                break;
            case 3:
                b = qRound((5.0 * a + t22() + t23() + t24(points)) / 8.0);
                g = qRound((t11() * 2.0 + a * 5.0 + t22() + t23() + t24(points)) / 10.0);
                passed = passedSimExamination(t11(), a, t22(), t23(), t24(points));
                break;
            default:
                b = qRound((5.0 * a + t22() + t23() + t24()) / 8.0);
                g = qRound((t11() * 2.0 + a * 5.0 + t22() + t23() + t24()) / 10.0);
                passed = passedSimExamination(t11(), a, t22(), t23(), t24());
                break;
            }
            if (aGrade != getGrade(a) || bGrade != getGrade(b) || gGrade != getGrade(g) || passed != passedOld) {
                list.push_back({i, getGrade(a), getGrade(b), getGrade(g), passed});
                if (passed)
                    passedOld = passed;
                aGrade = getGrade(a);
                bGrade = getGrade(b);
                gGrade = getGrade(g);
            }
        }
        return list;
    }

    std::vector<SimEintrag> fillMEPR(int nr)
    {
        std::vector<SimEintrag> list;
        int a, b, g;
        bool passed = false, passedOld = false;
        std::string aGrade = getGrade(0), bGrade = getGrade(0), gGrade = getGrade(0);
        if (checkMAllowed() && nr > 0) {
            for (int i = 0; i <= 100; i++) {
                switch (nr) {
                case 1:
                    a = t22(i);
                    b = qRound((5.0 * t21() + t22(i) + t23() + t24()) / 8.0);
                    g = qRound((t11() * 2.0 + t21() * 5.0 + t22(i) + t23() + t24()) / 10.0);
                    passed = passedSimExamination(t11(), t21(), t22(i), t23(), t24());
                    break;
                case 2:
                    a = t23(i);
                    b = qRound((5.0 * t21() + t22() + t23(i) + t24()) / 8.0);
                    g = qRound((t11() * 2.0 + t21() * 5.0 + t22() + t23(i) + t24()) / 10.0);
                    passed = passedSimExamination(t11(), t21(), t22(), t23(i), t24());
                    break;
                case 3:
                    a = t24(i);
                    b = qRound((5.0 * t21() + t22() + t23() + t24(i)) / 8.0);
                    g = qRound((t11() * 2.0 + t21() * 5.0 + t22() + t23() + t24(i)) / 10.0);
                    passed = passedSimExamination(t11(), t21(), t22(), t23(), t24(i));
                    break;
                default:
                    a = 0;
                    b = qRound((5.0 * t21() + t22() + t23() + t24()) / 8.0);
                    g = qRound((t11() * 2.0 + t21() * 5.0 + t22() + t23() + t24()) / 10.0);
                    passed = passedSimExamination(t11(), t21(), t22(), t23(), t24());
                    break;
                }
                if (aGrade != getGrade(a) || bGrade != getGrade(b) || gGrade != getGrade(g) || passed != passedOld) {
                    list.push_back({i, getGrade(a), getGrade(b), getGrade(g), passed});
                    if (passed)
                        passedOld = passed;
                    aGrade = getGrade(a);
                    bGrade = getGrade(b);
                    gGrade = getGrade(g);
                }
            }
        }
        return list;
    }
};

} // namespace

std::string getGrade(int points)
{
    std::string grade = "ungen\xC3\xBCgend";
    if (points >= 30) grade = "mangelhaft";
    if (points >= 50) grade = "ausreichend";
    if (points >= 67) grade = "befriedigend";
    if (points >= 81) grade = "gut";
    if (points >= 92) grade = "sehr gut";
    return grade;
}

Ergebnis auswerten(const Zustand &z, bool mitSimulation)
{
    MW m;
    m.s = z;
    m.radioChecked = z.radio;
    Ergebnis r;

    // writeResults()
    int nr = 0, points = 0;
    const int ga1 = z.ga1, ga2 = z.ga2, wiso = z.wiso;
    m.labelPointsT21 = m.t21();

    if (m.checkMAllowed()) {
        r.mAllowed = true;
        if (m.couldPass(1) && ga1 < 50) {
            r.radioEnabled[1] = true;
            if (m.radioChecked == 1) { nr = 1; points = z.mepPunkte; }
        } else if (m.radioChecked == 1) {
            m.radioChecked = 0;
        }
        if (m.couldPass(2) && ga2 < 50) {
            r.radioEnabled[2] = true;
            if (m.radioChecked == 2) { nr = 2; points = z.mepPunkte; }
        } else if (m.radioChecked == 2) {
            m.radioChecked = 0;
        }
        if (m.couldPass(3) && wiso < 50) {
            r.radioEnabled[3] = true;
            if (m.radioChecked == 3) { nr = 3; points = z.mepPunkte; }
        } else if (m.radioChecked == 3) {
            m.radioChecked = 0;
        }
    } else {
        m.radioChecked = 0;
    }

    r.nr = nr;
    r.points = points;
    r.t2 = m.t2(nr, points);
    r.all = m.calcAll(nr, points);

    // fillPRFG()/fillMEPR() lesen getOralNr()/getOralPoints() (Radiobutton)
    const int oralNr = m.radioChecked;
    const int oralPoints = (oralNr > 0) ? z.mepPunkte : 0;
    if (mitSimulation) {
        r.prfg = m.fillPRFG(oralNr, oralPoints);
        r.mepr = m.fillMEPR(oralNr);
    }

    m.label_t21 = m.t21();
    m.label_t22 = (nr == 1) ? m.t22(points) : m.t22();
    m.label_t23 = (nr == 2) ? m.t23(points) : m.t23();
    m.label_t24 = (nr == 3) ? m.t24(points) : m.t24();
    r.t21 = m.label_t21;
    r.t22 = m.label_t22;
    r.t23 = m.label_t23;
    r.t24 = m.label_t24;
    r.status = m.hasPassedExamination();
    return r;
}

} // namespace legacy
