# Create a custom library
add_library(
  my-custom-lib
  lib/myutils.cc
  lib/simlogs.cc
  lib/simconf.cc
)

add_library(
  gym-lib
  rl/gym.cc
  rl/utilgym.cc
)

# Define existing Simulation Scripts
set(sim_files 
  rlsim
)

foreach(file IN LISTS sim_files)
# Link the custom library to the scratch executable
build_exec(
  EXECNAME ${file}
  SOURCE_FILES sim/${file}.cc
  LIBRARIES_TO_LINK my-custom-lib
                    gym-lib
                    ${ns3-libs}
                    ${ns3-contrib-libs}

  EXECUTABLE_DIRECTORY_PATH ${CMAKE_OUTPUT_DIRECTORY}/scratch/raterl
)
endforeach()