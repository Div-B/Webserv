CXX = c++
CXXFLAGS = -std=c++20 -Wall -Wextra -Werror -O2 -MMD -MP

NAME = webserv

SRCS = main.cpp \
		Router.cpp\
		configParser.cpp\
		connection.cpp\
		HttpRequest.cpp\
		HttpResponse.cpp\
		server.cpp\

OBJS = $(SRCS:.cpp=.o)
DEPS = $(OBJS:.o=.d)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ 

-include $(DEPS)

%.o: %.cpp $(INC)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(DEPS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re