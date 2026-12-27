Result collect (string text, string error)
{
    return Result () {
        output = text,
        message = error
    };
}

Result failure (int status, string error)
{
    return Result.with_status (status)
    {
        message = error
    };
}
