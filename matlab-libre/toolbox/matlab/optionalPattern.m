function p = optionalPattern(motif)
%OPTIONALPATTERN Motif facultatif.
%   P = OPTIONALPATTERN(MOTIF) prend MOTIF s'il est là, et s'en passe sinon.
%
%   Exemple :
%      extract("foo foobar", "foo" + optionalPattern("bar"))      % ["foo"; "foobar"]
%
%   Voir aussi PATTERN, ASMANYOFPATTERN, ASFEWOFPATTERN.
    motif = pattern(motif);
    p = pattern.faire(['(?:' motif.Expression ')?'], ...
                      ['optionalPattern(' motif.Ecriture ')'], motif);
end
