function dbgCasse
try
    error('essai:attrapee', 'attrapee');
catch
end
eval('error(''essai:eval'', ''dans un eval'')', 'secours = 1;');
warning('essai:avis', 'attention');
error('essai:libre', 'libre');
end
