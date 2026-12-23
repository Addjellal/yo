classdef ExceptionEssai < MException
    % Une exception à soi : son code voyage avec elle.
    properties
        Code = 0
    end
    methods
        function o = ExceptionEssai(code)
            o@MException('essai:code', 'code %d', code);
            o.Code = code;
        end
    end
end
