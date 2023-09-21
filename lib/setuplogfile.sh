#!/bin/bash

#Copyright (C) 2023, INESC TEC
#This file is part of RateRL https://gitlab.inesctec.pt/pub/ctm-win/raterl.
#
#RateRL is free software: you can redistribute it and/or modify
#it under the terms of the GNU General Public License as published by
#the Free Software Foundation, either version 3 of the License, or
#(at your option) any later version.
#
#RateRL is distributed in the hope that it will be useful,
#but WITHOUT ANY WARRANTY; without even the implied warranty of
#MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#GNU General Public License for more details.
#
#You should have received a copy of the GNU General Public License
#along with RateRL.  If not, see <http://www.gnu.org/licenses/>.


simType=$1
argdir=$2
now=$(date +%Y%m%d%H%M%S)
wd=$(pwd)

if [[ $simType == "eval" ]];
then
	dirprefix="e";
elif [[ $simType == "train" ]];
then
	dirprefix="t";
else
	echo "Error: Valid simTypes are <eval> and <train>. Not <$simType>.";
	exit 1;
fi

if [[ -z "$argdir" ]];
then
	rundir="$wd/results/${dirprefix}${now}"
else
	rundir="$wd/results/$argdir"
fi

if [[ ! -d "$rundir" ]];
then
	mkdir $rundir
fi

cp $wd/config/config.json $rundir

echo "$rundir" | tr -d '\n'
exit 0;
