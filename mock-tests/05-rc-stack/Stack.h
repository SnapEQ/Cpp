#pragma once

#include <iosfwd>

// DO NOT change the public interface - TestStack.cpp depends on it.
// You MAY add anything to the private sections (members, helper methods, nested structs).

class Stack {

    private:
        struct StackBuffer;
        StackBuffer* buffer_;
        void detach(int minSize);
        void release();
    public:

        class ElemRef {

            private:
                Stack& stack_;
                int idx_;
            public:
                ElemRef(Stack& stack, int index);

                operator int() const;
                ElemRef& operator=(int value);
                ElemRef& operator=(const ElemRef& other);
                ElemRef& operator+=(int value);
                ElemRef& operator-=(int value);
                ElemRef& operator++();
                int operator++(int);
        };

        Stack();
        Stack(const Stack& other);
        Stack& operator=(const Stack& other);
        ~Stack();

        void push(int value);
        int pop();
        int top() const;
        bool isEmpty() const;
        int size() const;
        void clear();

        int operator[](int index) const;
        ElemRef operator[](int index);

        Stack operator+(const Stack& rhs) const;
        Stack& operator+=(const Stack& rhs);

        bool operator==(const Stack& rhs) const;
        bool operator!=(const Stack& rhs) const;

        int refCount() const;
        bool sharesWith(const Stack& other) const;

        friend std::ostream& operator<<(std::ostream& out, const Stack& stack);
        friend std::istream& operator>>(std::istream& in, Stack& stack);
};
