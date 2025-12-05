#ifndef STUDENT_H
#define STUDENT_H

#include <string>
#include <iostream>
#include <vector>
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <map>
#include <sstream>
#include <iomanip>

namespace Trading
{

    // ============================================================================
    //                               CLASS Student
    // ============================================================================

    class Student
    {
    private:
        std::string name;
        int age;
        double averageGrade;
        char groupCode;
        bool examPassed;
        std::string specialty;
        int course;
        std::string university;

    public:
        // Constructor default
        Student()
            : name(""),
              age(0),
              averageGrade(0.0),
              groupCode('A'),
              examPassed(false),
              specialty("Computer Science"),
              course(1),
              university("Unknown University")
        {
        }
        Student(const std::string &name,
                int age,
                double averageGrade,
                char groupCode,
                bool examPassed)
            : name(name),
              age(age),
              averageGrade(averageGrade),
              groupCode(groupCode),
              examPassed(examPassed),
              specialty("Computer Science"),
              course(1),
              university("Unknown University")
        {
        }

        // Розширений конструктор (який використовується в main.cpp)
        Student(const std::string &name,
                int age,
                double averageGrade,
                char groupCode,
                bool examPassed,
                const std::string &specialty)
            : name(name),
              age(age),
              averageGrade(averageGrade),
              groupCode(groupCode),
              examPassed(examPassed),
              specialty(specialty),
              course(1),
              university("Unknown University")
        {
        }

        // Ще більш розширений конструктор
        Student(const std::string &name,
                int age,
                double averageGrade,
                char groupCode,
                bool examPassed,
                const std::string &specialty,
                int course,
                const std::string &university)
            : name(name),
              age(age),
              averageGrade(averageGrade),
              groupCode(groupCode),
              examPassed(examPassed),
              specialty(specialty),
              course(course),
              university(university)
        {
        }

        // ------------------------------- GETTERS --------------------------------
        const std::string &GetName() const { return name; }
        int GetAge() const { return age; }
        double GetAverageGrade() const { return averageGrade; }
        char GetGroupCode() const { return groupCode; }
        bool IsExamPassed() const { return examPassed; }
        const std::string &GetSpecialty() const { return specialty; }
        int GetCourse() const { return course; }
        const std::string &GetUniversity() const { return university; }

        // ------------------------------- SETTERS --------------------------------
        void SetName(const std::string &v) { name = v; }
        void SetAge(int v) { age = v; }
        void SetAverageGrade(double v) { averageGrade = v; }
        void SetGroupCode(char v) { groupCode = v; }
        void SetExamPassed(bool v) { examPassed = v; }
        void SetSpecialty(const std::string &v) { specialty = v; }
        void SetCourse(int v) { course = v; }
        void SetUniversity(const std::string &v) { university = v; }

        // ----------------------------- BUSINESS LOGIC ---------------------------

        bool EligibleForScholarship(double threshold) const
        {
            return averageGrade >= threshold && examPassed;
        }

        bool IsAdult() const
        {
            return age >= 18;
        }

        void PromoteCourse()
        {
            if (course < 6)
            {
                ++course;
            }
        }

        std::string ToShortString() const
        {
            std::ostringstream oss;
            oss << name << " (" << specialty
                << ", course " << course << ")";
            return oss.str();
        }

        void Print() const
        {
            std::cout << "=== STUDENT ===\n";
            std::cout << "Name        : " << name << "\n";
            std::cout << "Age         : " << age << "\n";
            std::cout << "AverageGrade: " << averageGrade << "\n";
            std::cout << "Group       : " << groupCode << "\n";
            std::cout << "Specialty   : " << specialty << "\n";
            std::cout << "Course      : " << course << "\n";
            std::cout << "University  : " << university << "\n";
            std::cout << "ExamPassed  : " << (examPassed ? "yes" : "no") << "\n";
        }
    };

    // ============================================================================
    //                          StudentValidator
    // ============================================================================

    class StudentValidator
    {
    public:
        static bool IsNameValid(const std::string &name)
        {
            return !name.empty() && name.size() <= 100;
        }

        static bool IsAgeValid(int age)
        {
            return age >= 15 && age <= 120;
        }

        static bool IsGradeValid(double g)
        {
            return g >= 0.0 && g <= 100.0;
        }

        static bool IsCourseValid(int c)
        {
            return c >= 1 && c <= 6;
        }

        static bool Validate(const Student &s, std::string &error)
        {
            if (!IsNameValid(s.GetName()))
            {
                error = "Invalid student name";
                return false;
            }
            if (!IsAgeValid(s.GetAge()))
            {
                error = "Invalid age";
                return false;
            }
            if (!IsGradeValid(s.GetAverageGrade()))
            {
                error = "Invalid average grade";
                return false;
            }
            if (!IsCourseValid(s.GetCourse()))
            {
                error = "Invalid course";
                return false;
            }
            return true;
        }
    };

    // ============================================================================
    //                          StudentFormatter
    // ============================================================================

    class StudentFormatter
    {
    public:
        static std::string ToLine(const Student &s)
        {
            // CSV-form
            std::ostringstream oss;
            oss << s.GetName() << ";"
                << s.GetAge() << ";"
                << s.GetAverageGrade() << ";"
                << s.GetGroupCode() << ";"
                << (s.IsExamPassed() ? 1 : 0) << ";"
                << s.GetSpecialty() << ";"
                << s.GetCourse() << ";"
                << s.GetUniversity();
            return oss.str();
        }

        static Student FromLine(const std::string &line)
        {
            std::vector<std::string> parts;
            std::string tmp;
            std::istringstream iss(line);
            while (std::getline(iss, tmp, ';'))
            {
                parts.push_back(tmp);
            }
            if (parts.size() != 8)
            {
                throw std::runtime_error("Invalid student line format");
            }

            Student s(
                parts[0],
                std::stoi(parts[1]),
                std::stod(parts[2]),
                parts[3].empty() ? 'A' : parts[3][0],
                (parts[4] == "1"),
                parts[5],
                std::stoi(parts[6]),
                parts[7]);
            return s;
        }

        static std::string ToPrettyString(const Student &s)
        {
            std::ostringstream oss;
            oss << "Student: " << s.GetName()
                << ", age " << s.GetAge()
                << ", avg=" << std::fixed << std::setprecision(2) << s.GetAverageGrade()
                << ", group=" << s.GetGroupCode()
                << ", course=" << s.GetCourse()
                << ", specialty=" << s.GetSpecialty();
            return oss.str();
        }
    };

    // ============================================================================
    //                          StudentFilter
    // ============================================================================

    class StudentFilter
    {
    public:
        static std::vector<Student> FilterByScholarship(
            const std::vector<Student> &list, double threshold)
        {
            std::vector<Student> out;
            for (const auto &s : list)
            {
                if (s.EligibleForScholarship(threshold))
                {
                    out.push_back(s);
                }
            }
            return out;
        }

        static std::vector<Student> FilterBySpecialty(
            const std::vector<Student> &list, const std::string &spec)
        {
            std::vector<Student> out;
            for (const auto &s : list)
            {
                if (s.GetSpecialty() == spec)
                {
                    out.push_back(s);
                }
            }
            return out;
        }

        static std::vector<Student> FilterByCourse(
            const std::vector<Student> &list, int course)
        {
            std::vector<Student> out;
            for (const auto &s : list)
            {
                if (s.GetCourse() == course)
                {
                    out.push_back(s);
                }
            }
            return out;
        }
    };

    // ============================================================================
    //                          StudentStatistics
    // ============================================================================

    class StudentStatistics
    {
    public:
        static double AverageGrade(const std::vector<Student> &list)
        {
            if (list.empty())
                return 0.0;
            double sum = 0.0;
            for (const auto &s : list)
            {
                sum += s.GetAverageGrade();
            }
            return sum / static_cast<double>(list.size());
        }

        static double MaxGrade(const std::vector<Student> &list)
        {
            if (list.empty())
                return 0.0;
            double maxVal = list.front().GetAverageGrade();
            for (const auto &s : list)
            {
                if (s.GetAverageGrade() > maxVal)
                {
                    maxVal = s.GetAverageGrade();
                }
            }
            return maxVal;
        }

        static double MinGrade(const std::vector<Student> &list)
        {
            if (list.empty())
                return 0.0;
            double minVal = list.front().GetAverageGrade();
            for (const auto &s : list)
            {
                if (s.GetAverageGrade() < minVal)
                {
                    minVal = s.GetAverageGrade();
                }
            }
            return minVal;
        }

        static int CountExamsPassed(const std::vector<Student> &list)
        {
            int count = 0;
            for (const auto &s : list)
            {
                if (s.IsExamPassed())
                    count++;
            }
            return count;
        }

        static std::map<int, int> CountByCourse(const std::vector<Student> &list)
        {
            std::map<int, int> result;
            for (const auto &s : list)
            {
                result[s.GetCourse()]++;
            }
            return result;
        }
    };

    // ============================================================================
    //                          StudentRepository (in-memory)
    // ============================================================================

    class StudentRepository
    {
    private:
        std::vector<Student> students;

    public:
        void Add(const Student &s)
        {
            students.push_back(s);
        }

        bool RemoveByName(const std::string &name)
        {
            auto it = std::remove_if(
                students.begin(), students.end(),
                [&](const Student &s)
                { return s.GetName() == name; });
            if (it == students.end())
                return false;
            students.erase(it, students.end());
            return true;
        }

        Student *FindByName(const std::string &name)
        {
            for (auto &s : students)
            {
                if (s.GetName() == name)
                    return &s;
            }
            return nullptr;
        }

        std::vector<Student> FindByGroup(char groupCode) const
        {
            std::vector<Student> result;
            for (const auto &s : students)
            {
                if (s.GetGroupCode() == groupCode)
                {
                    result.push_back(s);
                }
            }
            return result;
        }

        const std::vector<Student> &GetAll() const
        {
            return students;
        }

        void PrintAllShort() const
        {
            std::cout << "=== STUDENT REPOSITORY ===\n";
            for (const auto &s : students)
            {
                std::cout << StudentFormatter::ToPrettyString(s) << "\n";
            }
        }
    };

} // namespace Trading

#endif // STUDENT_H
