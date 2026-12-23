nom = [tempname '.txt'];
diary(nom)
x = 3
disp('un')
fonctionInconnueDuJournal(2)
diary off
disp('deux')
texte = fileread(nom); delete(nom)
attendu = sprintf(['x = 3\nx = 3\n\ndisp(''un'')\nun\nfonctionInconnueDuJournal(2)\nError: ' ...
    'Unrecognized function or variable ''fonctionInconnueDuJournal''.\ndiary off\n']);
fprintf('journal %d\n', strcmp(texte, attendu))
