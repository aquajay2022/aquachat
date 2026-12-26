# aquachat
This project initially started after me learning sockets in C, but evolved to a bit more than just learning sockets, as it also involves epoll and basic multithreading.

# TODO: 
 1) Implement proper error handling on both sides (Approached from a different perspective, works well)
 2) Fix the UI that sometimes can be quirky (Considered complete for now, unless I decide to move to a complete TUI)
 3) Refactor the code, standardize the syntax used (I can mark this as sort of complete, I'm happy with where the code is right now, so I will leave i there)

The TODO list might expand, but for now I'm keeping it simple, as I want to keep it simple and not expand on the ideas in it too much, fixing issues as I encounter them.


For now I will start to work on a serializer/deserializer that will later be implemented into this, after that I will probably refactor this even more, to check for epoll edge cases and so on, for now I'm happy with the progress made here. (Complete at a basic, working stage), serializer repo can be found at: https://github.com/aquajay2022/lib_serializer

# Issues
 With the latest commit to the client.c file, I have broken how the /dc feature functions, will fix it in the span of today

Thank you for your passion and support.
