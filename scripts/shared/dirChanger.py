#This library is small class because iphones suck
#I dont believe it this too much, so I will only use ot on IOs
#also IOs will not be able to do releases liek wasm and what not and other stupid stuff

#use only is IOs will be tweaking too much...

import platform

class dirChanger():
    curDir = "" #has to be set, dir that changes
    slash = "/"
    if platform.system() == "Windows":
        slash = "\\"

    def chdir(self, changeDir):
        dirArr = changeDir.split(self.slash)

        for folder in dirArr:
            if folder == "..":
                change = self.curDir.split(self.slash)
                #how "pythonic"
                self.curDir = "".join(change[i] + self.slash for i in range(len(change)-1))[0:-1]
            else:
                self.curDir += self.slash + folder

    def printOut(self):
        print(self.curDir)

#TEST
if __name__ == "__main__":
    chdir = dirChanger()
    chdir.printOut()
    chdir.chdir("..")
    chdir.printOut()

    chdir.chdir("test")
    chdir.chdir("test")
    chdir.chdir("test")
    chdir.chdir("test")
    chdir.printOut()
    
    chdir.chdir("..")
    chdir.printOut()